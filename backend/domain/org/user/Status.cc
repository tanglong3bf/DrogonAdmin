#include "Status.h"

#include "common/exception/BusinessException.h"
#include <trantor/utils/Logger.h>

using namespace std;

string toString(const Status &status)
{
    switch (status)
    {
        case Status::Enabled:
            return "Enabled";
        case Status::Disabled:
            return "Disabled";
    }
    LOG_ERROR << "错误的 Status :" << static_cast<int32_t>(status);
    return "Status::[error]";
}

Status statusFromValue(const std::int32_t value)
{
    switch (value)
    {
        case 0:
            return Status::Enabled;
        case 1:
            return Status::Disabled;
    }
    throw BusinessException{"状态取值不合法，仅支持 0（正常）、1（禁用）",
                            drogon::k422UnprocessableEntity};
}
