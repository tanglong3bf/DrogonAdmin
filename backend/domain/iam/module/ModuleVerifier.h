#pragma once

#include "ModuleRepository.h"
#include "common/framework/DrAdminObject.hpp"
#include <drogon/utils/coroutine.h>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

class ModuleVerifier : public DrAdminObject<ModuleVerifier>
{
  public:
    /**
     * @brief 校验模块没有子模块
     */
    drogon::Task<> verifyNoSubmodule(const int32_t moduleId) const;

    /**
     * @brief 校验模块存在
     */
    drogon::Task<> verifyModuleExists(const int32_t moduleId) const;

    /**
     * @brief 校验模块名称未被使用
     */
    drogon::Task<> verifyModuleNameNotDuplicated(
        const std::string &name,
        const std::optional<int32_t> parentId) const;

    /**
     * @brief 校验功能存在
     */
    drogon::Task<> verifyActionExists(std::int32_t actionId) const;

    /**
     * @brief 校验功能属于模块
     */
    drogon::Task<> verifyActionsBelongsToModule(
        std::int32_t moduleId,
        const std::vector<std::int32_t> &actionIds) const;

    /**
     * @brief 校验功能code不重复
     */
    drogon::Task<> verifyActionCodesNotDuplicated(
        const std::vector<int32_t> &actionIds,
        const std::vector<std::string> &codes) const;

    /**
     * @brief 校验功能列表与模块下全部功能严格一致
     */
    drogon::Task<> verifyActionsMatchModule(
        std::int32_t moduleId,
        const std::vector<std::int32_t> &actionIds) const;

    /**
     * @brief 校验跨模块前置功能：存在、不属于当前模块、数据权限规则满足
     */
    drogon::Task<> verifyDependencyActions(
        std::int32_t moduleId,
        const std::vector<std::int32_t> &dependencyActionIds,
        const std::vector<std::pair<std::int64_t, std::int64_t>>
            &dependencyLinks,
        const std::unordered_map<std::int64_t, bool> &lowDataPermissions) const;

    /**
     * @brief 校验跨模块依赖连线不构成循环
     */
    drogon::Task<> verifyDependencyNoCycle(
        std::int32_t moduleId,
        const std::vector<std::pair<std::int64_t, std::int64_t>> &allLinks,
        const std::vector<std::pair<std::int64_t, std::int64_t>> &crossLinks)
        const;

    /**
     * @brief 校验指定功能未被其他模块引用为前置功能
     */
    drogon::Task<> verifyActionsNotReferencedAsDependency(
        std::int32_t moduleId,
        const std::vector<std::int32_t> &actionIds) const;

  private:
    ModuleRepositoryPtr moduleRepository_{
        drogon::DrClassMap::getSingleInstance<ModuleRepository>()};
};

using ModuleVerifierPtr = std::shared_ptr<ModuleVerifier>;
