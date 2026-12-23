#pragma once

#include <string>

class PhoneNumber
{
  public:
    explicit PhoneNumber(const std::string &value);

    explicit operator std::string() const;
    const std::string &value() const;

    bool operator==(const PhoneNumber &rhs) const;

  private:
    bool valid() const;

  private:
    std::string value_;
};
