#pragma once

#include <drogon/HttpController.h>

/**
 * @brief 健康检查控制器
 *
 * 供进程存活探针与容器编排就绪探针使用，端点均在免登录白名单中
 */
class HealthController : public drogon::HttpController<HealthController>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(HealthController::health,
                  "/health",
                  drogon::Get,
                  drogon::Options);
    ADD_METHOD_TO(HealthController::ready,
                  "/ready",
                  drogon::Get,
                  drogon::Options);
    METHOD_LIST_END

    /**
     * @brief 存活检查：进程能处理请求即返回200
     */
    drogon::Task<drogon::HttpResponsePtr> health(
        const drogon::HttpRequestPtr req) const;

    /**
     * @brief 就绪检查：数据库与Redis均可用才返回200，否则503
     */
    drogon::Task<drogon::HttpResponsePtr> ready(
        const drogon::HttpRequestPtr req) const;
};
