#pragma once

#include <drogon/HttpTypes.h>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

/**
 * @brief 端点到功能权限代码的集中映射表
 *
 * 未入表的端点仅要求登录，不做权限拦截。
 */

/// 单条映射：路由pattern + HTTP方法 → 所需功能代码（任一命中即放行）
struct EndpointPermissionEntry
{
    std::string_view pattern;
    drogon::HttpMethod method;
    std::vector<std::string_view> codes;
};

/**
 * @brief 查询端点所需的功能代码，未登记的端点返回nullptr
 *
 * 首次调用时把映射表构建为(pattern, method)→codes的哈希索引，之后O(1)查询
 */
inline const std::vector<std::string_view> *requiredPermissionCodes(
    std::string_view pattern,
    drogon::HttpMethod method)
{
    pattern = pattern.substr(0, pattern.find('?'));
    static const std::vector<EndpointPermissionEntry> table = {
        // 部门管理
        {"/dept/tree", drogon::Get, {"dept:query"}},
        {"/dept", drogon::Post, {"dept:create"}},
        {"/dept/([1-9]\\d*)", drogon::Patch, {"dept:update"}},
        {"/dept/([1-9]\\d*)", drogon::Delete, {"dept:delete"}},
        {"/dept/sort", drogon::Post, {"dept:sort"}},
        // 测试辅助：仅 base.sql 授予测试角色
        {"/test/cache/dept/invalidate",
         drogon::Post,
         {"test:cache:invalidate"}},
        // 用户管理
        {"/user", drogon::Get, {"user:query"}},
        {"/user", drogon::Post, {"user:create"}},
        {"/user/([1-9]\\d*)", drogon::Patch, {"user:update"}},
        {"/user/([1-9]\\d*)", drogon::Delete, {"user:delete"}},
        // 角色管理
        {"/role", drogon::Get, {"role:query"}},
        {"/role", drogon::Post, {"role:create"}},
        {"/role/([1-9]\\d*)", drogon::Patch, {"role:update"}},
        {"/role/([1-9]\\d*)", drogon::Delete, {"role:delete"}},
        {"/role/assignable", drogon::Get, {"role:query"}},
        {"/role/([1-9]\\d*)/permission", drogon::Get, {"role:query"}},
        {"/role/([1-9]\\d*)/permission", drogon::Put, {"role:update"}},
        // 模块管理
        {"/module/tree", drogon::Get, {"module:query"}},
        {"/module", drogon::Post, {"module:create"}},
        {"/module/([1-9]\\d*)", drogon::Patch, {"module:update"}},
        {"/module/([1-9]\\d*)", drogon::Delete, {"module:delete"}},
        {"/module/sort", drogon::Post, {"module:sort"}},
        {"/module/([1-9]\\d*)/actions", drogon::Put, {"module:assign_actions"}},
        // 菜单管理
        {"/menu/tree", drogon::Get, {"menu:query"}},
        {"/menu", drogon::Post, {"menu:create"}},
        {"/menu/([1-9]\\d*)", drogon::Patch, {"menu:update"}},
        {"/menu/([1-9]\\d*)", drogon::Delete, {"menu:delete"}},
        {"/menu/sort", drogon::Post, {"menu:sort"}},
    };

    static const auto index = [] {
        std::unordered_map<std::string, const std::vector<std::string_view> *>
            map;
        for (const auto &entry : table)
        {
            map.emplace(std::string(entry.pattern) + '|' +
                            std::to_string(static_cast<int>(entry.method)),
                        &entry.codes);
        }
        return map;
    }();

    const auto it = index.find(std::string(pattern) + '|' +
                               std::to_string(static_cast<int>(method)));
    return it == index.end() ? nullptr : it->second;
}
