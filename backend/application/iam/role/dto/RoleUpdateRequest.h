#pragma once

#include "domain/iam/role/RelationType.h"
#include "domain/iam/role/QuotaType.h"
#include "common/util/NullableValue.hpp"
#include "common/util/Utilities.hpp"
#include <drogon/HttpRequest.h>
#include <jsoncpp/json/value.h>

/**
 * @brief 角色更新请求
 */
struct RoleUpdateRequest
{
    RoleUpdateRequest() = default;
    RoleUpdateRequest(const Json::Value &json);

    GETTER(name)
    GETTER(code)
    GETTER(description)
    GETTER(quotaType)
    GETTER(userQuota)
    GETTER(relationType)
    GETTER(version)
    GETTER(deptIds)

  private:
    std::optional<std::string> name_;                             ///< 角色名称
    std::optional<std::string> code_;                             ///< 角色编码
    drogon_admin::util::NullableValue<std::string> description_;  ///< 角色描述
    std::optional<QuotaType> quotaType_;                          ///< 限制类型
    drogon_admin::util::NullableValue<int32_t> userQuota_;        ///< 限制数量
    std::optional<RelationType> relationType_;                    ///< 关联类型
    std::int32_t version_;                         ///< 乐观锁版本号
    std::optional<std::vector<int32_t>> deptIds_;  ///< 关联部门
};

namespace drogon
{
template <>
RoleUpdateRequest fromRequest(const HttpRequest &req);
}  // namespace drogon
