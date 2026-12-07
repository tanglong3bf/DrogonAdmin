#include "common/exception/BusinessException.h"
#include "common/util/JwtPayload.hpp"
#include "DrogonJwtUtil/src/JwtUtil.h"
#include <drogon/drogon.h>
#include <drogon/nosql/RedisException.h>
#include <drogon/nosql/RedisResult.h>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>

using namespace std;
using namespace drogon;
using namespace drogon::utils;

namespace
{
/// 测试鉴权：开启开关，命令行指定时才启用
constexpr string_view kTestAuthFlag = "--test-auth";
/// 测试鉴权：指定凭据的命令行参数前缀
constexpr string_view kTestTokenOption = "--test-token=";
/// 测试鉴权：请求头字段名
constexpr string_view kTestAuthHeader = "X-Test-Token";
/// 测试鉴权：指定以哪个用户身份放行，不传时使用默认值
constexpr string_view kTestUserIdHeader = "X-Test-User-Id";
/// 测试鉴权：默认用户id
constexpr int32_t kTestUserId = 1;

/// 测试鉴权：本次进程的随机凭据，未启用时为空
string testAuthToken;
}  // namespace

int main(int argc, char *argv[])
{
    // 命令行解析：测试鉴权仅在显式指定 --test-auth 时启用
    bool enableTestAuth = false;
    string configuredTestToken;
    for (int i = 1; i < argc; ++i)
    {
        const string_view arg{argv[i]};
        if (arg == kTestAuthFlag)
        {
            enableTestAuth = true;
        }
        else if (arg.starts_with(kTestTokenOption))
        {
            configuredTestToken = string{arg.substr(kTestTokenOption.size())};
        }
    }
    if (!enableTestAuth && !configuredTestToken.empty())
    {
        LOG_WARN << kTestTokenOption << "未生效：需要同时指定 "
                 << kTestAuthFlag;
    }

    app().registerBeginningAdvice([] {
        // clang-format off
        LOG_INFO <<
"\n▄▄▄▄▄▄                                         ▄▄▄▄      ▄▄                    "
"\n███▀▀██▄                                     ▄██▀▀██▄    ██          ▀▀        "
"\n███  ███ ████▄ ▄███▄ ▄████ ▄███▄ ████▄       ███  ███ ▄████ ███▄███▄ ██  ████▄ "
"\n███  ███ ██ ▀▀ ██ ██ ██ ██ ██ ██ ██ ██ ▀▀▀▀▀ ███▀▀███ ██ ██ ██ ██ ██ ██  ██ ██ "
"\n██████▀  ██    ▀███▀ ▀████ ▀███▀ ██ ██       ███  ███ ▀████ ██ ██ ██ ██▄ ██ ██ "
"\n                        ██                                                     "
"\n                      ▀▀▀                                                      "
"\nVersion: " VER_STR
"\n";
        // clang-format on
    });

    const auto getAllowOrigin = []() -> unordered_set<string> & {
        static auto config = app().getCustomConfig();
        static unordered_set<string> allowOrigin;
        for (const auto &item : config["allowOrigin"])
        {
            allowOrigin.insert(item.asString());
        }
        return allowOrigin;
    };

    // CORS
    app().registerSyncAdvice(
        [&getAllowOrigin](const HttpRequestPtr &req) -> HttpResponsePtr {
            if (req->method() != Options)
            {
                return nullptr;
            }
            LOG_DEBUG << "为" << req->getPath() << "处理OPTIONS请求";

            static const auto &allowOrigin = getAllowOrigin();
            if (allowOrigin.count(req->getHeader("origin")) == 0)
            {
                return nullptr;
            }

            auto resp = HttpResponse::newHttpResponse();
            resp->addHeader("access-control-allow-origin",
                            req->getHeader("origin"));
            resp->addHeader("access-control-allow-methods",
                            "GET,POST,PUT,DELETE,PATCH");
            resp->addHeader("access-control-allow-headers",
                            "Authorization,content-type,x-captcha-id");
            resp->addHeader("access-control-allow-credentials", "true");
            return resp;
        });
    app().registerPreSendingAdvice(
        [&getAllowOrigin](const HttpRequestPtr &req,
                          const HttpResponsePtr &resp) {
            if (!resp->getHeader("access-control-allow-origin").empty())
            {
                return;
            }
            static const auto &allowOrigin = getAllowOrigin();
            if (allowOrigin.count(req->getHeader("origin")) != 0)
            {
                resp->addHeader("access-control-allow-origin",
                                req->getHeader("origin"));
                resp->addHeader("access-control-allow-credentials", "true");
            }
        });

    /// @defgroup globalExceptionHandler 统一异常处理
    /// @{
    app().setExceptionHandler(
        [](const std::exception &e,
           const HttpRequestPtr &req,
           std::function<void(const HttpResponsePtr &)> &&callback) {
            stringstream ss;
            ss << "处理" << req->getPath();
            if (req->getQuery().size() > 0)
            {
                ss << "?" << req->getQuery();
            }
            ss << " (" << req->getMethodString() << ") 时抛出了一个异常： "
               << e.what();

            const auto *businessException =
                dynamic_cast<const BusinessException *>(&e);
            if (businessException != nullptr &&
                static_cast<int>(businessException->getCode()) < 500)
            {
                LOG_WARN << ss.str();
            }
            else
            {
                LOG_ERROR << ss.str();
            }

            if (businessException == nullptr)
            {
                Json::Value json;
                json["code"] = -1;
                json["error"] = "未知错误";
                auto resp = HttpResponse::newHttpJsonResponse(json);
                resp->setStatusCode(k500InternalServerError);
                callback(resp);
                return;
            }
            Json::Value json;
            json["code"] = -1;
            json["error"] = businessException->what();
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(businessException->getCode());
            callback(resp);
        });
    /// @}

    // 为jwt设置私钥
    app().registerBeginningAdvice([] {
        tl::jwt::JwtUtil *jwtUtil = app().getPlugin<tl::jwt::JwtUtil>();
        if (jwtUtil == nullptr)
        {
            LOG_ERROR << "获取插件失败，请检查配置文件";
            return;
        }
        jwtUtil->setSecret(
            base64Decode("RHJvZ29uLWlzLXRoZS1iZXN0LXdlYi1mcmFtZXdvcmstaW4tdGhlL"
                         "XdvcmxkIQ=="));
    });

    // 头像文件处理
    app().registerPreRoutingAdvice([](const HttpRequestPtr &req,
                                      AdviceCallback &&ac,
                                      AdviceChainCallback &&acc) {
        // 前端请求路径：/${custom_config.img_prefix}/${MD5}.${ext}
        auto &config = app().getCustomConfig();
        string imgPrefix = config.get("img_prefix", "/uploads").asString();
        regex re{"^" + imgPrefix + "/([\\dA-F]{32})\\.(jpe?g|png)$"};
        smatch matchResult;
        if (!regex_match(req->getPath(), matchResult, re))
        {
            acc();
            return;
        }

        // MD5
        string fileNameNoExt = matchResult[1];
        // ext
        string extension = matchResult[2];

        // 实际文件地址：${app.upload_path}/${MD5}.${ext}
        HttpResponsePtr resp = HttpResponse::newFileResponse(format(
            "{}/{}.{}", app().getUploadPath(), fileNameNoExt, extension));
        ac(resp);
    });

    // 测试鉴权：启用时确定本次进程的凭据（未指定则随机生成）
    app().registerBeginningAdvice([enableTestAuth, configuredTestToken] {
        if (!enableTestAuth)
        {
            return;
        }
        testAuthToken =
            configuredTestToken.empty() ? getUuid() : configuredTestToken;
        LOG_WARN << "[TEST AUTH ENABLED] " << kTestAuthHeader << ": "
                 << testAuthToken << " -> userId 由请求头 " << kTestUserIdHeader
                 << " 指定，缺省 " << kTestUserId;
    });

    // 登录检查
    app().registerPreHandlingAdvice([](const HttpRequestPtr &req,
                                       AdviceCallback &&ac,
                                       AdviceChainCallback &&acc) {
        static const auto jwtUtil_ = app().getPlugin<tl::jwt::JwtUtil>();
        static const auto whiteList =
            app().getCustomConfig()["login_check_white_list"];

        // 放行白名单接口
        for (const auto &item : whiteList)
        {
            if (req->getPath() == item.asString())
            {
                acc();
                return;
            }
        }

        // 测试鉴权：携带启动时打印的凭据即放行，不走验签与黑名单
        if (!testAuthToken.empty() &&
            req->getHeader(string{kTestAuthHeader}) == testAuthToken)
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
                    LOG_WARN << "测试鉴权：非法的 " << kTestUserIdHeader
                             << " = " << userIdHeader;
                    Json::Value json;
                    json["code"] = -1;
                    json["error"] = string{kTestUserIdHeader} + " 必须是整数";
                    auto resp = HttpResponse::newHttpJsonResponse(json);
                    resp->setStatusCode(k400BadRequest);
                    ac(resp);
                    return;
                }
            }
            req->getAttributes()->insert("userId", testUserId);
            acc();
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
                const auto &userInfo = *result.second;
                const auto jti = userInfo.get("jti", "").asString();
                const auto userId = userInfo["user_id"].as<int32_t>();
                if (jti.empty())
                {
                    req->getAttributes()->insert("userId", userId);
                    acc();
                    return;
                }
                // 登出后的token已加入黑名单，不再放行
                static const auto redisClient = app().getRedisClient();
                const auto key = "blacklist:" + jti;
                redisClient->execCommandAsync(
                    [req, ac, acc, userId](const nosql::RedisResult &res) {
                        if (res.asInteger() == 1)
                        {
                            LOG_WARN << "黑名单命中：userId=" << userId;
                            Json::Value json;
                            json["code"] = -1;
                            json["error"] = "登录已过期";
                            auto resp = HttpResponse::newHttpJsonResponse(json);
                            resp->setStatusCode(k401Unauthorized);
                            ac(resp);
                            return;
                        }
                        req->getAttributes()->insert("userId", userId);
                        acc();
                    },
                    [req, acc, userId](const nosql::RedisException &e) {
                        // Redis异常时放行，避免缓存故障导致整个系统无法访问
                        LOG_WARN << "查询token黑名单失败：" << e.what();
                        req->getAttributes()->insert("userId", userId);
                        acc();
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
                ac(resp);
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
        ac(resp);
    });

    app().loadConfigFile("./config.json");
    app().run();
    return 0;
}
