#include "common/advices/Metrics.h"
#include "common/advices/SecurityHeaders.h"
#include "common/exception/BusinessException.h"
#include "common/filter/EndpointPermissions.h"
#include "common/filter/LoginCheckFilter.h"
#include "DrogonJwtUtil/src/JwtUtil.h"
#include <drogon/drogon.h>
#include <string>
#include <string_view>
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

    // 统一安全响应头与请求ID：静态头、X-Request-ID生成与注入、头像缓存豁免
    registerSecurityHeaders();

    registerMetrics();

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
            // drogon 转换数字路径参数时抛出的异常，属客户端错误
            const auto *outOfRange =
                dynamic_cast<const std::out_of_range *>(&e);
            const auto *invalidArg =
                dynamic_cast<const std::invalid_argument *>(&e);

            HttpStatusCode status;
            std::string error;
            if (businessException != nullptr)
            {
                // 业务异常文案约定不含敏感信息，直接透传
                if (static_cast<int>(businessException->getCode()) < 500)
                {
                    LOG_WARN << ss.str();
                }
                else
                {
                    LOG_ERROR << ss.str();
                }
                status = businessException->getCode();
                error = businessException->what();
            }
            else if (outOfRange != nullptr || invalidArg != nullptr)
            {
                LOG_WARN << ss.str();
                status = k400BadRequest;
                error =
                    outOfRange != nullptr ? "参数超出整数范围" : "参数格式错误";
            }
            else
            {
                LOG_ERROR << ss.str();
                status = k500InternalServerError;
                error = "未知错误";
            }

            Json::Value json;
            json["code"] = -1;
            json["error"] = error;
            auto resp = HttpResponse::newHttpJsonResponse(json);
            resp->setStatusCode(status);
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

    // 端点级权限拦截：路由匹配后、handler前，按集中映射表校验JWT携带的功能权限
    app().registerPreHandlingAdvice([](const HttpRequestPtr &req,
                                       AdviceCallback &&ac,
                                       AdviceChainCallback &&accb) {
        // 测试鉴权放行时不做权限拦截
        if (req->getAttributes()->find("testAuth"))
        {
            accb();
            return;
        }
        const auto *requiredCodes =
            requiredPermissionCodes(req->getMatchedPathPattern(),
                                    req->method());
        // 未登记的端点仅要求登录，不做权限拦截
        if (requiredCodes == nullptr)
        {
            accb();
            return;
        }
        const auto &permissions =
            req->getAttributes()->get<std::unordered_set<std::string>>(
                "permissions");
        for (const auto &code : *requiredCodes)
        {
            if (permissions.count(std::string{code}) != 0)
            {
                accb();
                return;
            }
        }
        std::string requiredStr;
        for (const auto &code : *requiredCodes)
        {
            if (!requiredStr.empty())
            {
                requiredStr += ",";
            }
            requiredStr += code;
        }
        LOG_WARN << "权限不足：userId="
                 << req->getAttributes()->get<int32_t>("userId") << ", "
                 << req->getMethodString() << " " << req->getPath()
                 << ", 所需功能代码=" << requiredStr;
        Json::Value json;
        json["code"] = -1;
        json["error"] = "权限不足";
        auto resp = HttpResponse::newHttpJsonResponse(json);
        resp->setStatusCode(k403Forbidden);
        ac(resp);
    });

    // 测试鉴权：启用时确定本次进程的凭据（未指定则随机生成）
    app().registerBeginningAdvice([enableTestAuth, configuredTestToken] {
        LoginCheckFilter::initTestAuth(enableTestAuth, configuredTestToken);
    });

    app().loadConfigFile("./config.json");
    app().run();
    return 0;
}
