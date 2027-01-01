#pragma once

#include <drogon/HttpResponse.h>
#include <json/value.h>
#include <string>
#include <string_view>
#include <cstdint>

/**
 * @brief 权限配置响应（角色在某模块下的功能权限）
 */
struct PermissionResponse
{
    /**
     * @brief 功能字段取自 Action，权限字段取自 Permission
     */
    PermissionResponse(std::int32_t actionId,
                       std::string_view name,
                       std::string_view code,
                       bool hasDataPermission,
                       bool enabled,
                       std::int16_t scope);

    /**
     * @brief 转json
     */
    Json::Value toJson() const;

  private:
    std::int32_t actionId_;
    std::string name_;
    std::string code_;
    bool hasDataPermission_;
    bool enabled_;
    std::int16_t scope_;
};

namespace drogon
{
template <>
HttpResponsePtr toResponse(const std::vector<PermissionResponse> &response);
}  // namespace drogon
