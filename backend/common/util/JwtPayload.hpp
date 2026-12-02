#pragma once

#include <drogon/utils/Utilities.h>
#include <json/json.h>
#include <optional>
#include <string>
#include <memory>

// 从 JWT 第二段（payload）中解析 JSON，不校验签名。
// 签名校验应交给 JwtUtil::decode；本函数仅当 payload 需脱离验签单独读取时使用
inline std::optional<Json::Value> parseJwtPayload(const std::string &token)
{
    const auto parts = drogon::utils::splitString(token, ".");
    if (parts.size() != 3)
    {
        return std::nullopt;
    }
    const auto payloadStr = drogon::utils::base64Decode(parts[1]);
    Json::Value payload;
    Json::CharReaderBuilder builder;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    if (!reader->parse(payloadStr.data(),
                       payloadStr.data() + payloadStr.size(),
                       &payload,
                       nullptr))
    {
        return std::nullopt;
    }
    return payload;
}
