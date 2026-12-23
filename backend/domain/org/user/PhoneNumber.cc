#include "PhoneNumber.h"

#include "common/exception/BusinessException.h"
#include <regex>

using namespace std;

PhoneNumber::PhoneNumber(const string &value) : value_{value}
{
    if (!valid())
    {
        throw BusinessException{"手机号格式错误，须为 1[3-9] 开头的 11 位数字",
                                drogon::k422UnprocessableEntity};
    }
}

PhoneNumber::operator string() const
{
    return value_;
}

const string &PhoneNumber::value() const
{
    return value_;
}

bool PhoneNumber::operator==(const PhoneNumber &rhs) const
{
    return value_ == rhs.value_;
}

bool PhoneNumber::valid() const
{
    static const regex phone_regex{R"(^1[3-9]\d{9}$)"};
    return regex_match(value_, phone_regex);
}
