#include "HealthController.h"

#include "common/exception/BusinessException.h"
#include <exception>

using namespace std;
using namespace drogon;

Task<HttpResponsePtr> HealthController::health(const HttpRequestPtr req) const
{
    Json::Value json;
    {
        Json::Value data;
        data["status"] = "up";
        json["data"] = data;
    }
    co_return HttpResponse::newHttpJsonResponse(json);
}

Task<HttpResponsePtr> HealthController::ready(const HttpRequestPtr req) const
{
    try
    {
        co_await app().getDbClient()->execSqlCoro("SELECT 1");
    }
    catch (const exception &e)
    {
        LOG_WARN << "ready 探测失败：数据库不可用，" << e.what();
        throw BusinessException("服务未就绪：数据库不可用",
                                k503ServiceUnavailable);
    }

    try
    {
        co_await app().getRedisClient()->execCommandCoro("ping");
    }
    catch (const exception &e)
    {
        LOG_WARN << "ready 探测失败：Redis不可用，" << e.what();
        throw BusinessException("服务未就绪：Redis不可用",
                                k503ServiceUnavailable);
    }

    Json::Value json;
    {
        Json::Value data;
        data["status"] = "ready";
        json["data"] = data;
    }
    co_return HttpResponse::newHttpJsonResponse(json);
}
