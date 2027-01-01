#include "common/advices/Metrics.h"

#include <drogon/drogon.h>
#include <drogon/nosql/RedisClient.h>
#include <drogon/plugins/PromExporter.h>
#include <drogon/utils/coroutine.h>
#include <drogon/utils/monitoring/Counter.h>
#include <drogon/utils/monitoring/Gauge.h>
#include <drogon/utils/monitoring/Histogram.h>
#include <trantor/utils/Date.h>
#include <chrono>
#include <fstream>
#include <string>
#include <vector>

using namespace drogon;

void registerMetrics()
{
    static const auto kStartTime = std::chrono::steady_clock::now();

    // 在途请求数：进入路由+1，响应发送前-1
    app().registerPreRoutingAdvice([](const HttpRequestPtr &req) {
        static auto *prom = app().getPlugin<plugin::PromExporter>();
        if (prom == nullptr)
        {
            return;
        }
        try
        {
            static const auto inFlight = prom->getCollector<monitoring::Gauge>(
                "http_requests_in_flight");
            inFlight->metric({})->increment();
        }
        catch (const std::exception &e)
        {
            LOG_WARN << "在途请求计数失败：" << e.what();
        }
    });

    // 响应发送前：覆盖过滤器拒绝与框架应答，统计QPS、耗时与业务事件
    app().registerPreSendingAdvice([](const HttpRequestPtr &req,
                                      const HttpResponsePtr &resp) {
        static auto *prom = app().getPlugin<plugin::PromExporter>();
        if (prom == nullptr)
        {
            return;
        }
        try
        {
            static const auto total =
                prom->getCollector<monitoring::Counter>("http_requests_total");
            static const auto duration =
                prom->getCollector<monitoring::Histogram>(
                    "http_request_duration_seconds");
            static const auto inFlight = prom->getCollector<monitoring::Gauge>(
                "http_requests_in_flight");
            static const auto loginFailures =
                prom->getCollector<monitoring::Counter>("login_failures_total");
            static const auto rateLimited =
                prom->getCollector<monitoring::Counter>("rate_limited_total");
            static const std::vector<double> kBuckets = {
                0.01, 0.05, 0.1, 0.25, 0.5, 1, 2.5, 5, 10};

            const std::string method{req->getMethodString()};
            std::string path{req->getMatchedPathPattern()};
            if (path.empty())
            {
                path = "unmatched";
            }
            const auto status = static_cast<int>(resp->statusCode());
            const auto statusStr = std::to_string(status);

            total->metric({method, path, statusStr})->increment();
            inFlight->metric({})->decrement();

            // maxAge=0表示累计窗口不轮转，复用主事件循环避免额外线程
            const double seconds =
                (trantor::Date::now().microSecondsSinceEpoch() -
                 req->getCreationDate().microSecondsSinceEpoch()) /
                1e6;
            duration
                ->metric({method},
                         kBuckets,
                         std::chrono::seconds(0),
                         0,
                         app().getLoop())
                ->observe(seconds);

            if (path == "/login" && status >= 400)
            {
                loginFailures->metric({statusStr})->increment();
            }
            if (status == 429)
            {
                rateLimited->metric({path})->increment();
            }
        }
        catch (const std::exception &e)
        {
            LOG_WARN << "指标采集失败：" << e.what();
        }
    });

    // 进程采样与依赖探活：插件初始化完成后注册定时任务
    app().registerBeginningAdvice([] {
        auto *prom = app().getPlugin<plugin::PromExporter>();
        if (prom == nullptr)
        {
            LOG_ERROR << "PromExporter插件未启用，跳过指标定时采样";
            return;
        }
        try
        {
            const auto uptime =
                prom->getCollector<monitoring::Gauge>("process_uptime_seconds")
                    ->metric({});
            const auto memory =
                prom->getCollector<monitoring::Gauge>("process_memory_bytes")
                    ->metric({});
            const auto threads =
                prom->getCollector<monitoring::Gauge>("process_threads")
                    ->metric({});
            const auto dbUp =
                prom->getCollector<monitoring::Gauge>("dependency_up")
                    ->metric({"db"});
            const auto dbLatency =
                prom->getCollector<monitoring::Gauge>("dependency_latency_ms")
                    ->metric({"db"});
            const auto redisUp =
                prom->getCollector<monitoring::Gauge>("dependency_up")
                    ->metric({"redis"});
            const auto redisLatency =
                prom->getCollector<monitoring::Gauge>("dependency_latency_ms")
                    ->metric({"redis"});

            // 每秒读取/proc/self/status刷新进程指标
            app().getLoop()->runEvery(1.0, [uptime, memory, threads] {
                try
                {
                    uptime->set(
                        std::chrono::duration<double>(
                            std::chrono::steady_clock::now() - kStartTime)
                            .count());
                    std::ifstream status("/proc/self/status");
                    std::string line;
                    double rssBytes = 0;
                    double threadCount = 0;
                    while (std::getline(status, line))
                    {
                        if (line.starts_with("VmRSS:"))
                        {
                            rssBytes = std::stod(line.substr(6)) * 1024;
                        }
                        else if (line.starts_with("Threads:"))
                        {
                            threadCount = std::stod(line.substr(8));
                        }
                    }
                    memory->set(rssBytes);
                    threads->set(threadCount);
                }
                catch (const std::exception &e)
                {
                    LOG_WARN << "进程指标采样失败：" << e.what();
                }
            });

            // 每5秒探测数据库与Redis的可用性与延迟
            app().getLoop()->runEvery(
                5.0, [dbUp, dbLatency, redisUp, redisLatency] {
                    async_run([dbUp, dbLatency, redisUp, redisLatency]()
                                  -> Task<> {
                        try
                        {
                            const auto t0 = std::chrono::steady_clock::now();
                            co_await app().getDbClient()->execSqlCoro(
                                "SELECT 1");
                            dbUp->set(1);
                            dbLatency->set(
                                std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - t0)
                                    .count());
                        }
                        catch (const std::exception &e)
                        {
                            dbUp->set(0);
                            LOG_WARN << "数据库探测失败：" << e.what();
                        }
                        try
                        {
                            const auto t0 = std::chrono::steady_clock::now();
                            co_await app().getRedisClient()->execCommandCoro(
                                "PING");
                            redisUp->set(1);
                            redisLatency->set(
                                std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - t0)
                                    .count());
                        }
                        catch (const std::exception &e)
                        {
                            redisUp->set(0);
                            LOG_WARN << "Redis探测失败：" << e.what();
                        }
                    });
                });
        }
        catch (const std::exception &e)
        {
            LOG_ERROR << "指标collector注册不完整：" << e.what();
        }
    });
}
