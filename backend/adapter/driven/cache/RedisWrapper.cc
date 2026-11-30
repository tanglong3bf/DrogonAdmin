#include "RedisWrapper.h"

using namespace std;
using namespace drogon;
using namespace drogon::nosql;

void RedisWrapper::set(string_view key,
                       string_view value,
                       RedisExceptionCallback &&callback,
                       uint32_t expireTime) const
{
    string command;
    if (expireTime != 0)
    {
        command = format("SET %s %s EX {}", expireTime);
    }
    else
    {
        command = format("SET %s %s");
    }
    redisClient_->execCommandAsync([](const RedisResult & /*ignore*/) {},
                                   std::move(callback),
                                   command,
                                   key.data(),
                                   value.data());
}

Task<string> RedisWrapper::get(string_view key) const
{
    auto result = co_await redisClient_->execCommandCoro("GET %s", key.data());
    co_return result.asString();
}

Task<optional<string>> RedisWrapper::getOptional(string_view key) const
{
    auto result = co_await redisClient_->execCommandCoro("GET %s", key.data());
    if (result.isNil())
    {
        co_return nullopt;
    }
    co_return result.asString();
}

Task<> RedisWrapper::set(string_view key,
                         string_view value,
                         const uint32_t expireTime) const
{
    if (expireTime != 0)
    {
        co_await redisClient_->execCommandCoro("SET %s %s EX %d",
                                               key.data(),
                                               value.data(),
                                               expireTime);
    }
    else
    {
        co_await redisClient_->execCommandCoro("SET %s %s",
                                               key.data(),
                                               value.data());
    }
    co_return;
}

void RedisWrapper::del(string_view key, RedisExceptionCallback &&callback) const
{
    redisClient_->execCommandAsync([](const RedisResult & /*ignore*/) {},
                                   std::move(callback),
                                   "DEL %s",
                                   key.data());
}

Task<bool> RedisWrapper::exists(string_view key) const
{
    auto result =
        co_await redisClient_->execCommandCoro("EXISTS %s", key.data());
    co_return result.asInteger() == 1;
}
