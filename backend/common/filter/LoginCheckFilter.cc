#include "LoginCheckFilter.h"

#include "common/util/JwtPayload.hpp"
#include "common/util/rangesUtils.hpp"
#include "DrogonJwtUtil/src/JwtUtil.h"
#include <drogon/drogon.h>
#include <drogon/nosql/RedisException.h>
#include <drogon/nosql/RedisResult.h>
#include <charconv>
#include <string>
#include <string_view>
#include <unordered_map>
#include <system_error>
#include <cstdint>

using namespace std;
using namespace std::ranges;
using namespace drogon;
using namespace drogon::utils;

namespace
{
/// 测试鉴权：请求头字段名
constexpr string_view kTestAuthHeader = "X-Test-Token";
/// 测试鉴权：指定以哪个用户身份放行，不传时使用默认值
constexpr string_view kTestUserIdHeader = "X-Test-User-Id";
/// 测试鉴权：默认用户id
constexpr int32_t kTestUserId = 1;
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
    static const auto jwtUtil_ = app().getPlugin<tl::jwt::JwtUtil>();

    // 测试鉴权：携带启动时打印的凭据即放行，不走验签与黑名单
    if (!testAuthToken_.empty() &&
        req->getHeader(string{kTestAuthHeader}) == testAuthToken_)
    {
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
                Json::Value json;
                json["code"] = -1;
                json["error"] = string{kTestUserIdHeader} + " 必须是整数";
                auto resp = HttpResponse::newHttpJsonResponse(json);
                resp->setStatusCode(k400BadRequest);
                fcb(resp);
                return;
            }
        }
        req->getAttributes()->insert("userId", testUserId);
        req->getAttributes()->insert("testAuth", true);
        fccb();
        return;
    }

    const auto authorization = req->getHeader("Authorization");
    // 检查格式
    if (authorization.starts_with("Bearer "))
    {
        const auto token = authorization.substr(7);
        // 校验token
        const auto result = jwtUtil_->decode(token);
        if (result.first == tl::jwt::Result::Ok)
        {
            const Json::Value &userInfo = *result.second;

            const string jti = userInfo.get("jti", "").asString();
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

            const auto setAttributes = [=]() {
                req->getAttributes()->insert("userId", userId);
                req->getAttributes()->insert("deptId", deptId);
                req->getAttributes()->insert("roles", roles);
                req->getAttributes()->insert("permissions", permissions);
                req->getAttributes()->insert("permissionScopes",
                                             permissionScopes);
            };

            if (jti.empty())
            {
                setAttributes();
                fccb();
                return;
            }

            // 登出后的token已加入黑名单，不再放行
            static const auto redisClient = app().getRedisClient();
            const auto key = "blacklist:" + jti;
            redisClient->execCommandAsync(
                [req, fcb, fccb, userId, setAttributes](
                    const nosql::RedisResult &res) {
                    if (res.asInteger() == 1)
                    {
                        LOG_WARN << "黑名单命中：userId=" << userId;
                        Json::Value json;
                        json["code"] = -1;
                        json["error"] = "登录已过期";
                        auto resp = HttpResponse::newHttpJsonResponse(json);
                        resp->setStatusCode(k401Unauthorized);
                        fcb(resp);
                        return;
                    }
                    setAttributes();
                    fccb();
                },
                [fccb, setAttributes](const nosql::RedisException &e) {
                    // Redis异常时放行，避免缓存故障导致整个系统无法访问
                    LOG_WARN << "查询token黑名单失败：" << e.what();
                    setAttributes();
                    fccb();
                },
                "EXISTS %s",
                key.c_str());
            return;
        }
        else if (result.first == tl::jwt::Result::ExpiredToken)
        {
            int userId = -1;
            if (const auto payload = parseJwtPayload(token))
            {
                userId = payload->get("user_id", 0).asInt();
            }
            LOG_WARN << "token 过期：userId=" << userId;
            // token过期
            Json::Value json;
            json["code"] = -1;
            json["error"] = "登录已过期";
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(k401Unauthorized);
            fcb(resp);
            return;
        }
    }
    // 格式错误
    if (req->method() != Options)
    {
        LOG_WARN << "未登录：Authorization 缺失或格式错误，"
                 << req->getMethodString() << " " << req->getPath();
    }
    Json::Value json;
    json["code"] = -1;
    json["error"] = "未登录";
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(k401Unauthorized);
    fcb(resp);
}
