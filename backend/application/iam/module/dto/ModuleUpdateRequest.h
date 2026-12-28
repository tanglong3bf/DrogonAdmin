#pragma once

#include "common/util/NullableValue.hpp"
#include "common/util/Utilities.hpp"
#include <json/value.h>
#include <drogon/HttpRequest.h>
#include <optional>

struct ModuleUpdateRequest
{
    ModuleUpdateRequest() = default;
    ModuleUpdateRequest(const Json::Value &json);

    GETTER(name)
    GETTER(description)
    GETTER(version)

  private:
    std::optional<std::string> name_;
    drogon_admin::util::NullableValue<std::string> description_;
    std::int32_t version_;
};

namespace drogon
{
template <>
ModuleUpdateRequest fromRequest(const HttpRequest &req);
}  // namespace drogon
