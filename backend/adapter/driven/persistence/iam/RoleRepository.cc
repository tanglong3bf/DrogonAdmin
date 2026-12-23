#include "domain/iam/role/RoleRepository.h"

#include "common/framework/domain/ChangeableEntity.h"
#include "common/util/plugins/RelationQuery/src/RelationQuery.hpp"
#include "common/util/rangesUtils.hpp"
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Criteria.h>
#include <trantor/utils/Date.h>
#include <ranges>

using namespace std;
using namespace drogon;
using namespace drogon::orm;
using namespace drogon_model::drogon_admin_db;
using namespace tl;
using namespace tl::sql;
using namespace drogon_admin;

Task<size_t> RoleRepository::countBelongDept(const std::int32_t deptId,
                                             const DbClientPtr &dbClient) const
{
    auto sql =
        sqlGenerator()->getSql("count_belong_dept", {{"dept_id", deptId}});
    auto result = co_await dbClient->execSqlCoro(sql);
    co_return result[0][0].as<size_t>();
}

Task<vector<RoleDept>> RoleRepository::getExcludingDeptByDeptId(
    const std::int32_t deptId,
    const DbClientPtr &dbClient) const
{
    auto sql = sqlGenerator()->getSql("get_excluding_dept_by_dept_id",
                                      {{"dept_id", deptId}});
    auto result = co_await dbClient->execSqlCoro(sql);
    vector<SysRoleDept> sysRoleDeptList;
    for (const auto &row : result)
    {
        sysRoleDeptList.emplace_back(row);
    }
    co_return buildRoleDeptList(sysRoleDeptList);
}

Task<> RoleRepository::saveRoleDepts(const vector<RoleDept> &roleDeptList,
                                     const DbClientPtr &dbClient) const
{
    vector<SysRoleDept> newData;
    vector<SysRoleDept> toUpdate;
    vector<SysRoleDept> toDelete;

    for (const auto &roleDept : roleDeptList)
    {
        const auto status = roleDept.changingStatus();
        const auto item = static_cast<SysRoleDept>(roleDept);
        switch (status)
        {
            case ChangingStatus::NEW:
                newData.emplace_back(item);
                break;
            case ChangingStatus::UPDATED:
                toUpdate.emplace_back(item);
                break;
            case ChangingStatus::DELETED:
                toDelete.emplace_back(item);
                break;
            case ChangingStatus::UNCHANGED:
                // 未做更改，无需操作数据库
                break;
        }
    }

    if (toDelete.size() > 0)
    {
        const auto deptIdsView =
            toDelete | views::transform(&SysRoleDept::getValueOfDeptId);
        vector<int32_t> deptIds(deptIdsView.begin(), deptIdsView.end());
        auto criteria =
            Criteria{SysRoleDept::Cols::_role_id,
                     toDelete[0].getValueOfRoleId()} &&
            Criteria{SysRoleDept::Cols::_dept_id, CompareOperator::In, deptIds};
        co_await roleDeptMapper(dbClient).deleteBy(criteria);
    }
}

Task<size_t> RoleRepository::countByName(string_view name) const
{
    Criteria criteria{SysRole::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysRole::Cols::_name, name};
    co_return co_await roleMapper().count(criteria);
}

Task<size_t> RoleRepository::countByCode(string_view code) const
{
    Criteria criteria{SysRole::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria && Criteria{SysRole::Cols::_code, code};
    co_return co_await roleMapper().count(criteria);
}

Task<size_t> RoleRepository::countByIds(const vector<int32_t> &roleIds) const
{
    if (roleIds.size() == 0)
    {
        co_return 0;
    }
    Criteria criteria{SysRole::Cols::_deleted_by, CompareOperator::IsNull};
    criteria = criteria &&
               Criteria{SysRole::Cols::_role_id, CompareOperator::In, roleIds};
    co_return co_await roleMapper().count(criteria);
}

Task<> RoleRepository::save(Role &role) const
{
    switch (role.changingStatus())
    {
        case ChangingStatus::NEW:
        {
            const auto trans =
                co_await app().getDbClient()->newTransactionCoro();
            const auto sysRole = static_cast<SysRole>(role);
            // 插入本体
            const auto sysRoleInDb = co_await roleMapper(trans).insert(sysRole);
            // 获取id
            const auto roleId = sysRoleInDb.getValueOfRoleId();

            // 处理关联数据
            auto roleDepts = role.roleDepts();
            if (roleDepts.size() == 0)
            {
                co_return;
            }
            for (auto &dept : roleDepts)
            {
                dept.roleId_ = roleId;
            }

            // 关联数据转json
            Json::Value data{Json::arrayValue};
            for (const auto &dept : roleDepts)
            {
                const auto sysRoleDept = static_cast<SysRoleDept>(dept);
                data.append(sysRoleDept.toJson());
            }

            const auto sql = sqlGenerator()->getSql("multi_insert_role_dept",
                                                    {{"data", data}});
            co_await trans->execSqlCoro(sql);
            co_return;
        }
        case ChangingStatus::DELETED:
        {
            assert(role.roleId().has_value());
            assert(role.deletedBy().has_value());
            assert(role.deletedTime().has_value());
            const auto trans =
                co_await app().getDbClient()->newTransactionCoro();

            // 删除本体
            const auto result = co_await trans->execSqlCoro(
                "UPDATE sys_role SET version = version + 1, deleted_by = $1, "
                "deleted_time = $2 WHERE role_id = $3 AND version = $4",
                *role.deletedBy(),
                *role.deletedTime(),
                *role.roleId(),
                role.version());
            if (result.affectedRows() != 1)
            {
                trans->rollback();
                throw BusinessException{"删除期间数据发生变化，删除失败"};
            }

            // 级联删除角色的全部权限行
            co_await permissionMapper(trans).deleteBy(
                Criteria{SysPermission::Cols::_role_id, *role.roleId()});

            // 处理关联数据
            auto roleDepts = role.roleDepts();
            if (roleDepts.size() == 0)
            {
                co_return;
            }
            const auto deptIdsView =
                roleDepts | views::transform(&RoleDept::deptId);
            vector<int32_t> deptIds(deptIdsView.begin(), deptIdsView.end());
            co_await roleDeptMapper(trans).deleteBy(
                Criteria{SysRoleDept::Cols::_role_id, *role.roleId()} &&
                Criteria{SysRoleDept::Cols::_dept_id,
                         CompareOperator::In,
                         deptIds});
            co_return;
        }
        case ChangingStatus::UPDATED:
        {
            assert(role.roleId().has_value());
            assert(!role.deletedBy().has_value());
            assert(!role.deletedTime().has_value());
            const auto trans =
                co_await app().getDbClient()->newTransactionCoro();
            SysRole sysRole = static_cast<SysRole>(role);

            Json::Value json = sysRole.toJson();
            string sql =
                sqlGenerator()->getSql("update_role", {{"data", json}});
            const auto result = co_await trans->execSqlCoro(sql);
            if (result.affectedRows() != 1)
            {
                trans->rollback();
                throw BusinessException{"更新期间数据发生变化，更新失败"};
            }

            // 处理关联数据
            if (role.roleDepts().size() == 0)
            {
                co_return;
            }

            Json::Value newDepts{Json::arrayValue};
            vector<std::int32_t> deleteDeptIds;
            for (const auto &dept : role.roleDepts())
            {
                if (dept.isNew())
                {
                    Json::Value json{Json::objectValue};
                    json["role_id"] = *dept.roleId();
                    json["dept_id"] = dept.deptId();
                    json["created_by"] = *dept.createdBy();
                    json["created_time"] =
                        dept.createdTime()->toDbStringLocal();
                    newDepts.append(json);
                }
                else if (dept.isDeleted())
                {
                    deleteDeptIds.push_back(dept.deptId());
                }
            }

            if (newDepts.size() > 0)
            {
                auto insertSql =
                    sqlGenerator()->getSql("multi_insert_role_dept",
                                           {{"data", newDepts}});
                co_await trans->execSqlCoro(insertSql);
            }
            if (deleteDeptIds.size() > 0)
            {
                co_await roleDeptMapper(trans).deleteBy(
                    Criteria{SysRoleDept::Cols::_role_id, *role.roleId()} &&
                    Criteria{SysRoleDept::Cols::_dept_id,
                             CompareOperator::In,
                             deleteDeptIds});
            }
            co_return;
        }
        case ChangingStatus::UNCHANGED:
            co_return;
    }
}

Task<optional<Role>> RoleRepository::getById(int32_t roleId,
                                             RoleRelationFlags relationFlags,
                                             optional<int32_t> moduleId) const
{
    assert(hasFlag(relationFlags, RoleRelationFlags::Permissions) ==
           moduleId.has_value());

    optional<Role> role;
    if (hasFlag(relationFlags, RoleRelationFlags::Depts))
    {
        static const auto relationQuery = app().getPlugin<RelationQuery>();
        const auto query = Query<SysRole>("r").hasMany<SysRoleDept>(
            JoinOn("r.role_id", "rd.role_id"), "rd");
        const auto roleInDb = co_await relationQuery->findByCoro(
            query,
            "r.role_id = " + to_string(roleId) + " AND r.deleted_by IS NULL");
        if (roleInDb.empty())
        {
            co_return nullopt;
        }
        const auto &[sysRole, roleDepts] = roleInDb[0];
        role.emplace(sysRole);
        role->restoreDepts(roleDepts);
    }
    else
    {
        try
        {
            Criteria criteria{SysRole::Cols::_deleted_by,
                              CompareOperator::IsNull};
            criteria = criteria && Criteria{SysRole::Cols::_role_id, roleId};
            role.emplace(co_await roleMapper().findOne(criteria));
        }
        catch (const UnexpectedRows & /*ignore*/)
        {
            co_return nullopt;
        }
    }

    if (hasFlag(relationFlags, RoleRelationFlags::Permissions))
    {
        Criteria criteria{SysPermission::Cols::_role_id, roleId};
        criteria =
            criteria && Criteria{SysPermission::Cols::_module_id, moduleId};
        const auto permissionsInDb =
            co_await permissionMapper().findBy(criteria);
        role->restorePermissions(permissionsInDb);
    }

    co_return role;
}

drogon::Task<std::vector<Role>> RoleRepository::getByIds(
    const std::vector<std::int32_t> &roleIds,
    const bool /* withRelation */) const
{
    if (roleIds.empty())
    {
        co_return std::vector<Role>{};
    }

    static const auto relationQuery = app().getPlugin<RelationQuery>();

    const auto query = Query<SysRole>("r").hasMany<SysRoleDept>(
        JoinOn("r.role_id", "rd.role_id"), "rd");
    const auto rolesInDb =
        co_await relationQuery->findByCoro(query,
                                           "r.role_id IN (" +
                                               idListToString(roleIds) +
                                               ") AND r.deleted_by IS NULL");

    co_return rolesInDb | views::transform([this](const auto &roleInDb) {
        const auto &[role, roleDepts] = roleInDb;
        Role result{role};
        result.restoreDepts(roleDepts);
        return result;
    }) | ranges_utils::to<std::vector>();
}

Task<> RoleRepository::deletePermissionsByActionIds(
    const vector<int32_t> &actionIds,
    const DbClientPtr &dbClient) const
{
    if (actionIds.size() == 0)
    {
        co_return;
    }
    co_await permissionMapper(dbClient).deleteBy(Criteria{
        SysPermission::Cols::_action_id, CompareOperator::In, actionIds});
}

Task<size_t> RoleRepository::countPermissionByActionIds(
    const vector<int32_t> &actionIds) const
{
    Criteria criteria{SysPermission::Cols::_action_id,
                      CompareOperator::In,
                      actionIds};
    co_return co_await permissionMapper().count(criteria);
}

Task<vector<PermissionConfig>> RoleRepository::getPermissionConfigsByActionIds(
    const int32_t roleId,
    const vector<int32_t> &actionIds) const
{
    if (actionIds.empty())
    {
        co_return vector<PermissionConfig>{};
    }
    Criteria criteria{SysPermission::Cols::_role_id, roleId};
    criteria = criteria && Criteria{SysPermission::Cols::_action_id,
                                    CompareOperator::In,
                                    actionIds};
    const auto permissionsInDb = co_await permissionMapper().findBy(criteria);
    co_return permissionsInDb |
        views::transform([](const SysPermission &permission) {
            return PermissionConfig{permission.getValueOfActionId(),
                                    permission.getValueOfEnabled() != 0,
                                    static_cast<Scope>(
                                        permission.getValueOfScope())};
        }) |
        ranges_utils::to<vector>();
}

Task<> RoleRepository::savePermissions(const Role &role,
                                       const int32_t updatedBy) const
{
    assert(role.roleId().has_value());
    const auto trans = co_await app().getDbClient()->newTransactionCoro();

    // 聚合级乐观锁：权限更新时同时递增角色版本号
    const auto result = co_await trans->execSqlCoro(
        "UPDATE sys_role SET version = version + 1, updated_by = $1, "
        "updated_time = $2 WHERE role_id = $3 AND version = $4 AND deleted_by "
        "IS NULL",
        updatedBy,
        trantor::Date::now(),
        *role.roleId(),
        role.version());
    if (result.affectedRows() != 1)
    {
        trans->rollback();
        throw BusinessException{"更新期间数据发生变化，更新失败", k409Conflict};
    }

    Json::Value toInsert{Json::arrayValue};
    Json::Value toUpdate{Json::arrayValue};
    vector<int32_t> deletedActionIds;
    for (const auto &permission : role.permissions())
    {
        const auto item = static_cast<SysPermission>(permission);
        switch (permission.changingStatus())
        {
            case ChangingStatus::NEW:
                toInsert.append(item.toJson());
                break;
            case ChangingStatus::UPDATED:
                toUpdate.append(item.toJson());
                break;
            case ChangingStatus::DELETED:
                deletedActionIds.push_back(permission.actionId());
                break;
            case ChangingStatus::UNCHANGED:
                // 未做更改，无需操作数据库
                break;
        }
    }

    if (toInsert.size() > 0)
    {
        const auto sql = sqlGenerator()->getSql("multi_insert_permission",
                                                {{"data", toInsert}});
        co_await trans->execSqlCoro(sql);
    }
    if (toUpdate.size() > 0)
    {
        const auto sql = sqlGenerator()->getSql("multi_update_permission",
                                                {{"data", toUpdate}});
        co_await trans->execSqlCoro(sql);
    }

    if (!deletedActionIds.empty())
    {
        Criteria criteria{SysPermission::Cols::_role_id, *role.roleId()};
        criteria = criteria && Criteria{SysPermission::Cols::_action_id,
                                        CompareOperator::In,
                                        deletedActionIds};
        co_await permissionMapper(trans).deleteBy(criteria);
    }
}

vector<Role> RoleRepository::buildRoleList(
    const vector<SysRole> &sysRoleList) const
{
    vector<Role> result;
    for (const auto &sysRole : sysRoleList)
    {
        result.emplace_back(static_cast<Role>(sysRole));
    }
    return result;
}

vector<RoleDept> RoleRepository::buildRoleDeptList(
    const vector<SysRoleDept> &sysRoleDeptList) const
{
    vector<RoleDept> result;
    for (const auto &sysRoleDept : sysRoleDeptList)
    {
        result.emplace_back(static_cast<RoleDept>(sysRoleDept));
    }
    return result;
}

std::string RoleRepository::idListToString(
    const std::vector<std::int32_t> &roleIds) const
{
    std::string result;
    for (const auto &id : roleIds)
    {
        result += to_string(id) + ",";
    }
    result.pop_back();
    return result;
}

inline SqlGenerator *RoleRepository::sqlGenerator()
{
    static const auto sqlGenerator_ = app().getPlugin<SqlGenerator>();
    return sqlGenerator_;
}

inline CoroMapper<SysRole> RoleRepository::roleMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysRole>{dbClient};
}

inline CoroMapper<SysRoleDept> RoleRepository::roleDeptMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysRoleDept>{dbClient};
}

inline CoroMapper<SysPermission> RoleRepository::permissionMapper(
    const DbClientPtr &dbClient)
{
    return CoroMapper<SysPermission>{dbClient};
}
