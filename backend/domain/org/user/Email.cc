#include "Email.h"

#include "common/exception/BusinessException.h"
#include <regex>

using namespace std;

Email::Email(const string &value) : value_{value}
{
    if (!valid())
    {
        throw BusinessException{"邮箱格式错误，须形如 name@example.com",
                                drogon::k422UnprocessableEntity};
    }
}

Email::operator string() const
{
    return value_;
}

const string &Email::value() const
{
    return value_;
}

bool Email::operator==(const Email &rhs) const
{
    return value_ == rhs.value_;
}

bool Email::valid() const
{
    static const std::regex email_regex{
        R"(^[A-Za-z0-9_%+-]+(?:\.[A-Za-z0-9_%+-]+)*@(?:[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?\.)+[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?$)"};
    return std::regex_match(value_, email_regex);
}
