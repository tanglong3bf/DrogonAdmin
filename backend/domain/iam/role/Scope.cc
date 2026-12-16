#include "Scope.h"

std::string toString(const Scope &scope)
{
    switch (scope)
    {
        case Scope::All:
            return "All";
        case Scope::CurrentDeptAndChildDepts:
            return "CurrentDeptAndChildDepts";
        case Scope::CurrentDept:
            return "CurrentDept";
        case Scope::CurrentUser:
            return "CurrentUser";
    }
    LOG_ERROR << "错误的 Scope :" << static_cast<int32_t>(scope);
    return "Scope::[error]";
}
