#include "EnabledPermissionResponse.h"

EnabledPermissionResponse::EnabledPermissionResponse(
    const std::string_view code,
    const std::int16_t scope)
    : code_{code}, scope_{scope}
{
}
