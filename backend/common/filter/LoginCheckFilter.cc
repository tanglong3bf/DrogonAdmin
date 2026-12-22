#include "LoginCheckFilter.h"

#include "common/util/JwtPayload.hpp"
#include "DrogonJwtUtil/src/JwtUtil.h"
#include <drogon/drogon.h>
#include <drogon/nosql/RedisException.h>
#include <drogon/nosql/RedisResult.h>
#include <charconv>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <system_error>
#include <cstdint>

using namespace std;
using namespace std::ranges;
using namespace drogon;
using namespace drogon::nosql;
using namespace drogon::utils;
using namespace tl::jwt;

namespace
{
/// 测试鉴权：请求头字段名
constexpr string_view kTestAuthHeader = "X-Test-Token";
/// 测试鉴权：指定以哪个用户身份放行，不传时使用默认值
constexpr string_view kTestUserIdHeader = "X-Test-User-Id";
/// 测试鉴权：默认用户id
constexpr int32_t kTestUserId = 1;

/// 鉴权失败的统一响应
void reject(const FilterCallback &fcb, const string &error, HttpStatusCode code)
{
    Json::Value json;
    json["code"] = -1;
    json["error"] = error;
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(code);
    fcb(resp);
}

/// 把 JWT 载荷中的身份与权限信息写入请求 attributes
void setAuthAttributes(const HttpRequestPtr &req, const Json::Value &userInfo)
{
    const int32_t userId = userInfo["user_id"].as<int32_t>();
    const int32_t deptId = userInfo["dept_id"].as<int32_t>();

    unordered_set<string> roles;
    for (const auto item : userInfo["roles"])
    {
        roles.insert(item.asString());
    }

    unordered_set<string> permissions{};
    unordered_map<string, int16_t> permissionScopes{};
    for (const auto &scope : userInfo["permissions"].getMemberNames())
    {
        for (const auto &code : userInfo["permissions"][scope])
        {
            permissions.insert(code.asString());
            permissionScopes[code.asString()] =
                static_cast<int16_t>(stoi(scope));
        }
    }

    req->getAttributes()->insert("userId", userId);
    req->getAttributes()->insert("deptId", deptId);
    req->getAttributes()->insert("roles", roles);
    req->getAttributes()->insert("permissions", permissions);
    req->getAttributes()->insert("permissionScopes", permissionScopes);
}

/// 登出后的token已加入黑名单，不再放行；Redis异常时放行，避免缓存故障导致整个系统无法访问
void checkBlacklist(const HttpRequestPtr &req,
                    const Json::Value &userInfo,
                    const string &jti,
                    const FilterCallback &fcb,
                    const FilterChainCallback &fccb)
{
    static const auto redisClient = app().getRedisClient();
    const int32_t userId = userInfo["user_id"].as<int32_t>();
    const auto key = "blacklist:" + jti;
    redisClient->execCommandAsync(
        [req, userInfo, fcb, fccb, userId](const RedisResult &res) {
            if (res.asInteger() == 1)
            {
                LOG_WARN << "黑名单命中：userId=" << userId;
                reject(fcb, "登录已过期", k401Unauthorized);
                return;
            }
            setAuthAttributes(req, userInfo);
            fccb();
        },
        [req, userInfo, fccb](const RedisException &e) {
            LOG_WARN << "查询token黑名单失败：" << e.what();
            setAuthAttributes(req, userInfo);
            fccb();
        },
        "EXISTS %s",
        key.c_str());
}

/// 测试鉴权：携带启动时打印的凭据即放行，不走验签与黑名单；已处理返回true
bool tryTestAuth(const HttpRequestPtr &req,
                 const string &testAuthToken,
                 const FilterCallback &fcb,
                 const FilterChainCallback &fccb)
{
    if (testAuthToken.empty() ||
        req->getHeader(string{kTestAuthHeader}) != testAuthToken)
    {
        return false;
    }
    int32_t testUserId = kTestUserId;
    const auto userIdHeader = req->getHeader(string{kTestUserIdHeader});
    if (!userIdHeader.empty())
    {
        const auto *begin = userIdHeader.data();
        const auto *end = begin + userIdHeader.size();
        const auto [ptr, ec] = from_chars(begin, end, testUserId);
        if (ec != errc{} || ptr != end)
        {
            LOG_WARN << "测试鉴权：非法的 " << kTestUserIdHeader << " = "
                     << userIdHeader;
            reject(fcb,
                   string{kTestUserIdHeader} + " 必须是整数",
                   k400BadRequest);
            return true;
        }
    }
    req->getAttributes()->insert("userId", testUserId);
    req->getAttributes()->insert("testAuth", true);
    fccb();
    return true;
}
}  // namespace

string LoginCheckFilter::testAuthToken_;

void LoginCheckFilter::initTestAuth(bool enable, const string &configuredToken)
{
    if (!enable)
    {
        return;
    }
    testAuthToken_ = configuredToken.empty() ? getUuid() : configuredToken;
    LOG_WARN << "[TEST AUTH ENABLED] " << kTestAuthHeader << ": "
             << testAuthToken_ << " -> userId 由请求头 " << kTestUserIdHeader
             << " 指定，缺省 " << kTestUserId;
}

void LoginCheckFilter::doFilter(const HttpRequestPtr &req,
                                FilterCallback &&fcb,
                                FilterChainCallback &&fccb)
{
    static const auto jwtUtil_ = app().getPlugin<JwtUtil>();

    if (tryTestAuth(req, testAuthToken_, fcb, fccb))
    {
        return;
    }

    const auto authorization = req->getHeader("Authorization");
    // 检查格式
    if (authorization.starts_with("Bearer "))
    {
        const auto token = authorization.substr(7);
        // 校验token
        const auto result = jwtUtil_->decode(token);
        if (result.first == Result::Ok)
        {
            const Json::Value &userInfo = *result.second;
            const string jti = userInfo.get("jti", "").asString();
            if (jti.empty())
            {
                setAuthAttributes(req, userInfo);
                fccb();
                return;
            }
            checkBlacklist(req, userInfo, jti, fcb, fccb);
            return;
        }
        if (result.first == Result::ExpiredToken)
        {
            int userId = -1;
            if (const auto payload = parseJwtPayload(token))
            {
                userId = payload->get("user_id", 0).asInt();
            }
            LOG_WARN << "token 过期：userId=" << userId;
            reject(fcb, "登录已过期", k401Unauthorized);
            return;
        }
    }
    // 格式错误
    if (req->method() != Options)
    {
        LOG_WARN << "未登录：Authorization 缺失或格式错误，"
                 << req->getMethodString() << " " << req->getPath();
    }
    reject(fcb, "未登录", k401Unauthorized);
}
