#include "common/advices/SecurityHeaders.h"

#include <drogon/drogon.h>
#include <string>

void registerSecurityHeaders()
{
    // 静态安全头：每次响应创建时触发，无差别覆盖所有来源的响应
    drogon::app().registerHttpResponseCreationAdvice(
        [](const drogon::HttpResponsePtr &resp) {
            resp->addHeader("Cache-Control", "no-store");
            resp->addHeader("Content-Security-Policy",
                            "default-src 'none'; frame-ancestors 'none'");
            resp->addHeader("Permissions-Policy",
                            "geolocation=(), camera=(), microphone=()");
            resp->addHeader("X-Content-Type-Options", "nosniff");
            resp->addHeader("X-Frame-Options", "DENY");
        });

    // 请求ID：上游已带则透传
    drogon::app().registerPreRoutingAdvice(
        [](const drogon::HttpRequestPtr &req) {
            std::string id{req->getHeader("X-Request-ID")};
            if (id.empty())
            {
                id = drogon::utils::getUuid();
            }
            req->attributes()->insert("requestId", id);
        });

    // 发送前：写入请求ID；头像路径覆盖为可缓存，避免每次刷新重拉图片
    drogon::app().registerPreSendingAdvice(
        [](const drogon::HttpRequestPtr &req,
           const drogon::HttpResponsePtr &resp) {
            if (req->attributes()->find("requestId"))
            {
                resp->addHeader("X-Request-ID",
                                req->attributes()->get<std::string>(
                                    "requestId"));
            }
            // 401按RFC 9110 §11.1声明认证方案；403不带此头
            if (resp->statusCode() == drogon::k401Unauthorized)
            {
                resp->addHeader("WWW-Authenticate", "Bearer");
            }
            static const std::string imgPrefix =
                drogon::app()
                    .getCustomConfig()
                    .get("img_prefix", "/uploads")
                    .asString();
            if (req->getPath().starts_with(imgPrefix))
            {
                resp->addHeader("Cache-Control", "public, max-age=86400");
            }
        });
}
