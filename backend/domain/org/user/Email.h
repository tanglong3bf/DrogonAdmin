#pragma once

#include <string>

class Email
{
  public:
    explicit Email(const std::string &value);

    explicit operator std::string() const;
    const std::string &value() const;

    bool operator==(const Email &rhs) const;

  private:
    bool valid() const;

  private:
    std::string value_;
};
