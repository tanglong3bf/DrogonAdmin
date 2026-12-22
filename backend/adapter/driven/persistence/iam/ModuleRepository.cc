#include "domain/iam/module/ModuleRepository.h"

#include "common/util/rangesUtils.hpp"
#include <ranges>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_model::drogon_admin_db;
using namespace tl::sql;
using namespace drogon_admin;

Task<> ModuleRepository::save(const Module &module,
                              const DbClientPtr &dbClient) const
{
    switch (module.changingStatus())
    {
        case ChangingStatus::NEW:
            co_await moduleMapper(dbClient).insert(
                static_cast<SysModule>(module));
            co_return;
        case ChangingStatus::DELETED:
        {
            auto trans = co_await dbClient->newTransactionCoro();

            const auto result = co_await trans->execSqlCoro(
                "UPDATE sys_module SET deleted_by = $1, deleted_time = "
                "$2, version = version + 1 WHERE module_id = $3 "
                "AND "
                "version = $4",
                *module.deletedBy(),
                *module.deletedTime(),
                *module.moduleId(),
                module.version());
            if (result.affectedRows() != 1)
            {
                trans->rollback();
                throw BusinessException{"删除期间数据发生变化，删除失败"};
            }

            if (module.actions().size() > 0)
            {
                const auto rows =
                    module.actions() |
                    views::transform([](const Action &action) -> Json::Value {
                        return static_cast<SysAction>(action).toJson();
                    }) |
                    ranges_utils::to<vector>();
                co_await execMulti(trans, "multi_update_action", rows);
            }
            if (module.priorities().size() > 0)
            {
                co_await actionPriorityMapper(trans).deleteBy(
                    Criteria{SysActionPriority::Cols::_module_id,
                             module.moduleId()});
            }
            co_return;
        }
        case ChangingStatus::UPDATED:
        {
            auto trans = co_await dbClient->newTransactionCoro();

            const auto sysModule = static_cast<SysModule>(module);
            const string sql =
                sqlGenerator()->getSql("update_module",
                                       {{"data", sysModule.toJson()}});
            const auto result = co_await trans->execSqlCoro(sql);
            if (result.affectedRows() != 1)
            {
                trans->rollback();
                throw BusinessException{"更新期间数据发生变化，更新失败"};
            }

            const auto actionIds = co_await saveActions(trans, module);
            co_await savePriorities(trans, module, actionIds);
            co_return;
        }
        case ChangingStatus::UNCHANGED:
            co_return;
    }
}

Task<optional<Module>> ModuleRepository::getById(const std::int32_t moduleId,
                                                 const bool withRelation) const
{
    Criteria criteria{SysModule::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysModule::Cols::_module_id, moduleId};

    try
    {
        const auto sysModule = co_await moduleMapper().findOne(criteria);
        auto module = static_cast<Module>(sysModule);
        if (withRelation)
        {
            module.restoreActions(co_await actionMapper().findBy(criteria));
            module.restorePriorities(co_await actionPriorityMapper().findBy(
                Criteria{SysModule::Cols::_module_id, moduleId}));
        }
        co_return module;
    }
    catch (const UnexpectedRows & /*ignore*/)
    {
        co_return nullopt;
    }
}

Task<size_t> ModuleRepository::countSubModule(const std::int32_t moduleId) const
{
    Criteria criteria{SysModule::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysModule::Cols::_parent_id, moduleId};

    co_return co_await moduleMapper().count(criteria);
}

Task<std::int32_t> ModuleRepository::countNameByParentId(
    const string &name,
    const optional<std::int32_t> &parentId) const
{
    Criteria criteria{SysModule::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysModule::Cols::_name, name};
    if (parentId)
    {
        criteria = criteria && Criteria{SysModule::Cols::_parent_id, parentId};
    }
    else
    {
        criteria = criteria && Criteria{SysModule::Cols::_parent_id,
                                        CompareOperator::IsNull};
    }

    co_return co_await moduleMapper().count(criteria);
}

Task<optional<std::int32_t>> ModuleRepository::getMaxSubModuleSortNum(
    const optional<std::int32_t> parentId,
    const DbClientPtr &dbClient) const
{
    ParamList paramList;
    if (parentId)
    {
        paramList = {{"parent_id", *parentId}};
    }

    const auto sql =
        sqlGenerator()->getSql("get_max_sub_module_sort_num", paramList);

    const auto dbResult = co_await dbClient->execSqlCoro(sql);
    if (dbResult[0][0].isNull())
    {
        co_return std::nullopt;
    }
    co_return dbResult[0][0].as<std::int32_t>();
}

Task<vector<Module>> ModuleRepository::getByParentId(
    const optional<int32_t> &parentId) const
{
    Criteria criteria{SysModule::Cols::_deleted_by, CompareOperator::IsNull};
    criteria =
        criteria && (parentId ? Criteria{SysModule::Cols::_parent_id, *parentId}
                              : Criteria{SysModule::Cols::_parent_id,
                                         CompareOperator::IsNull});
    const auto moduleInDb = co_await moduleMapper().findBy(criteria);
    co_return moduleInDb | views::transform([](const auto &data) {
        return static_cast<Module>(data);
    }) | ranges_utils::to<vector>();
}

Task<> ModuleRepository::multiSave(const vector<Module> &modules,
                                   const vector<int32_t> &versions,
                                   const DbClientPtr &dbClient) const
{
    assert(modules.size() == versions.size());
    // 暂只考虑批量更新
    vector<SysModule> toUpdate;
    toUpdate.reserve(modules.size());
    for (const auto &module : modules)
    {
        if (module.changingStatus() == ChangingStatus::UPDATED)
        {
            toUpdate.push_back(static_cast<SysModule>(module));
        }
    }
    if (toUpdate.size() == 0)
    {
        LOG_WARN << "multiSave被调用，但没有需要更新的数据，请检查代码逻辑";
        co_return;
    }

    Json::Value dataList;
    for (const auto &module : toUpdate)
    {
        dataList.append(module.toJson());
    }
    Json::Value versionList;
    for (const auto &version : versions)
    {
        versionList.append(version);
    }

    const auto sql =
        sqlGenerator()->getSql("multi_update_module",
                               ParamList{{"data_list", dataList},
                                         {"version_list", versionList}});

    auto trans = co_await dbClient->newTransactionCoro();
    const auto result = co_await trans->execSqlCoro(sql);
    if (result.affectedRows() < modules.size())
    {
        trans->rollback();
        throw BusinessException{"更新期间数据发生变化，更新失败"};
    }
}

Task<optional<Action>> ModuleRepository::getActionById(
    const int32_t actionId) const
{
    Criteria criteria{SysAction::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysAction::Cols::_action_id, actionId};

    try
    {
        const auto sysAction = co_await actionMapper().findOne(criteria);
        co_return Action{sysAction};
    }
    catch (const orm::UnexpectedRows & /*ignore*/)
    {
        co_return nullopt;
    }
}

Task<vector<Action>> ModuleRepository::getActionByIds(
    const vector<std::int32_t> &actionIds) const
{
    assert(actionIds.size() > 0);

    Criteria criteria{SysAction::Cols::_deleted_by, CompareOperator::IsNull};
    criteria =
        criteria &&
        Criteria{SysAction::Cols::_action_id, CompareOperator::In, actionIds};

    co_return co_await actionMapper().findBy(criteria) |
        views::transform(
            [](const auto &data) { return static_cast<Action>(data); }) |
        ranges_utils::to<vector>();
}

drogon::Task<std::size_t> ModuleRepository::countCodes(
    const std::vector<int32_t> &actionIds,
    const std::vector<std::string> &codes) const
{
    Criteria criteria{SysModule::Cols::_deleted_by, CompareOperator::IsNull};
    if (codes.size() == 0)
    {
        co_return 0;
    }
    if (actionIds.size() > 0)
    {
        criteria = criteria && Criteria{SysAction::Cols::_action_id,
                                        CompareOperator::NotIn,
                                        actionIds};
    }
    criteria = criteria &&
               Criteria{SysAction::Cols::_code, CompareOperator::In, codes};
    co_return co_await actionMapper().count(criteria);
}

Task<vector<ActionPriority>> ModuleRepository::getPrioritiesByModuleId(
    const int32_t moduleId) const
{
    const auto prioritiesInDb = co_await actionPriorityMapper().findBy(
        Criteria{SysActionPriority::Cols::_module_id, moduleId});
    co_return prioritiesInDb |
        views::transform([](const SysActionPriority &priority) {
            return static_cast<ActionPriority>(priority);
        }) |
        ranges_utils::to<vector>();
}

Task<vector<Action>> ModuleRepository::getActionsByModuleId(
    const int32_t moduleId) const
{
    Criteria criteria{SysAction::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysAction::Cols::_module_id, moduleId};

    co_return co_await actionMapper().findBy(criteria) |
        views::transform(
            [](const auto &data) { return static_cast<Action>(data); }) |
        ranges_utils::to<vector>();
}

Task<vector<ActionPriority>> ModuleRepository::getAllPriorities() const
{
    const auto prioritiesInDb = co_await actionPriorityMapper().findAll();
    co_return prioritiesInDb |
        views::transform([](const SysActionPriority &priority) {
            return static_cast<ActionPriority>(priority);
        }) |
        ranges_utils::to<vector>();
}

Task<size_t> ModuleRepository::countDependencyReferences(
    const int32_t excludeModuleId,
    const vector<int32_t> &highActionIds) const
{
    assert(highActionIds.size() > 0);

    const auto priorities = co_await actionPriorityMapper().findBy(Criteria{
        SysActionPriority::Cols::_high_id, CompareOperator::In, highActionIds});
    size_t count = 0;
    for (const auto &priority : priorities)
    {
        if (priority.getValueOfModuleId() != excludeModuleId)
        {
            ++count;
        }
    }
    co_return count;
}

Task<Result> ModuleRepository::execMulti(const DbClientPtr &dbClient,
                                         const string &sqlKey,
                                         const vector<Json::Value> &rows) const
{
    Json::Value data{Json::arrayValue};
    for (const auto &row : rows)
    {
        data.append(row);
    }
    const auto sql = sqlGenerator()->getSql(sqlKey, {{"data", data}});
    co_return co_await dbClient->execSqlCoro(sql);
}

Task<ModuleRepository::ActionIdMapping> ModuleRepository::saveActions(
    const DbClientPtr &trans,
    const Module &module) const
{
    // 采用分别存储的方式，是因为无法保证新增的actionId是有顺序的
    vector<int64_t> newActionIds =
        module.actions() | views::filter([](const Action &action) {
            return action.actionId() > INT32_MAX;
        }) |
        views::transform(&Action::actionId) | ranges_utils::to<vector>();
    vector<int32_t> realActionIds;

    if (module.actions().size() > 0)
    {
        const auto toSysAction = [](const Action &action) -> SysAction {
            return static_cast<SysAction>(action);
        };

        const auto pipeline = [&](ChangingStatus status) {
            return module.actions() |
                   views::filter([status](const Action &action) {
                       return action.changingStatus() == status;
                   }) |
                   views::transform(toSysAction) | ranges_utils::to<vector>();
        };

        const auto newActions = pipeline(ChangingStatus::NEW);
        const auto updatedActions = pipeline(ChangingStatus::UPDATED);
        const auto deletedActions = pipeline(ChangingStatus::DELETED);

        if (newActions.size() > 0)
        {
            const auto result =
                co_await execMulti(trans,
                                   "multi_insert_action",
                                   newActions |
                                       views::transform(&SysAction::toJson) |
                                       ranges_utils::to<vector>());

            for (size_t i = 0; i < result.size(); ++i)
            {
                realActionIds.emplace_back(result[i][0].as<int32_t>());
            }
        }
        if (updatedActions.size() > 0 || deletedActions.size() > 0)
        {
            vector<Json::Value> rows;
            for (const auto &action : updatedActions)
            {
                rows.emplace_back(action.toJson());
            }
            for (const auto &action : deletedActions)
            {
                rows.emplace_back(action.toJson());
            }
            co_await execMulti(trans, "multi_update_action", rows);
        }
        if (deletedActions.size() > 0)
        {
            // 级联清理被删功能的权限行
            const vector<int32_t> deletedActionIds =
                deletedActions |
                views::transform(&SysAction::getValueOfActionId) |
                ranges_utils::to<vector<int32_t>>();
            co_await permissionMapper(trans).deleteBy(
                Criteria{SysPermission::Cols::_action_id,
                         CompareOperator::In,
                         deletedActionIds});
        }
    }

    co_return make_pair(std::move(newActionIds), std::move(realActionIds));
}

Task<> ModuleRepository::savePriorities(const DbClientPtr &trans,
                                        const Module &module,
                                        const ActionIdMapping &actionIds) const
{
    if (module.priorities().size() == 0)
    {
        co_return;
    }

    const auto &[newActionIds, realActionIds] = actionIds;
    // 把新增功能的临时id替换为库内真实id，找不到则保留原值
    const auto resolveId = [&](int64_t id) -> int64_t {
        if (id <= INT32_MAX)
        {
            return id;
        }
        const auto iter =
            ranges::find_if(newActionIds, [id](int64_t v) { return v == id; });
        return iter != newActionIds.end()
                   ? realActionIds[iter - newActionIds.begin()]
                   : id;
    };
    const auto replacePriorityId =
        [&](const ActionPriority &priority) -> ActionPriority {
        ActionPriority newPriority{priority};
        newPriority.highId_ = resolveId(priority.highId());
        newPriority.lowId_ = resolveId(priority.lowId());
        return newPriority;
    };

    const auto toSysPriority =
        [](const ActionPriority &priority) -> SysActionPriority {
        return static_cast<SysActionPriority>(priority);
    };

    const auto pipeline = [&](ChangingStatus status) {
        return module.priorities() |
               views::filter([status](const ActionPriority &priority) {
                   return priority.changingStatus() == status;
               }) |
               views::transform(replacePriorityId) |
               views::transform(toSysPriority) |
               ranges_utils::to<std::vector>();
    };

    const auto newPriorities = pipeline(ChangingStatus::NEW);
    const auto deletedPriorities = pipeline(ChangingStatus::DELETED);

    if (newPriorities.size() > 0)
    {
        co_await execMulti(trans,
                           "multi_insert_priority",
                           newPriorities |
                               views::transform(&SysActionPriority::toJson) |
                               ranges_utils::to<vector>());
    }
    if (deletedPriorities.size() > 0)
    {
        co_await execMulti(
            trans,
            "multi_delete_priority",
            deletedPriorities |
                views::transform(
                    [](const SysActionPriority &priority) -> Json::Value {
                        Json::Value item;
                        item["high_id"] = priority.getValueOfHighId();
                        item["low_id"] = priority.getValueOfLowId();
                        return item;
                    }) |
                ranges_utils::to<vector>());
    }
}

inline SqlGenerator *ModuleRepository::sqlGenerator()
{
    static const auto sqlGenerator_ = app().getPlugin<SqlGenerator>();
    return sqlGenerator_;
}

inline CoroMapper<SysModule> ModuleRepository::moduleMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysModule>{dbClient};
}

inline CoroMapper<SysAction> ModuleRepository::actionMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysAction>{dbClient};
}

inline CoroMapper<SysActionPriority> ModuleRepository::actionPriorityMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysActionPriority>{dbClient};
}

inline CoroMapper<SysPermission> ModuleRepository::permissionMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysPermission>{dbClient};
}
