#include "Sex.h"

#include "common/exception/BusinessException.h"
#include <trantor/utils/Logger.h>

using namespace std;

string toString(const Sex &sex)
{
    switch (sex)
    {
        case Sex::Unknown:
            return "Unknown";
        case Sex::Male:
            return "Male";
        case Sex::Female:
            return "Female";
    }
    LOG_ERROR << "错误的 Sex :" << static_cast<int32_t>(sex);
    return "Sex::[error]";
}

Sex sexFromValue(const std::int32_t value)
{
    switch (value)
    {
        case 0:
            return Sex::Unknown;
        case 1:
            return Sex::Male;
        case 2:
            return Sex::Female;
    }
    throw BusinessException{
        "性别取值不合法，仅支持 0（未知）、1（男）、2（女）",
        drogon::k422UnprocessableEntity};
}
