#pragma once

#include <type_traits>
#include <utility>
#include <variant>

namespace drogon_admin::util
{

/**
 * @brief 可空值类型，用于区分三种状态：不存在、存在但为null、存在且有值
 * @tparam T 值的类型
 */
template <typename T>
class NullableValue
{
    static_assert(!std::is_reference_v<T>,
                  "NullableValue cannot hold references");
    static_assert(!std::is_void_v<T>, "Use NullableValue<void> for void type");

  public:
    NullableValue() = default;

    [[nodiscard]] static constexpr NullableValue absent() noexcept
    {
        return NullableValue(std::monostate{});
    }

    [[nodiscard]] static constexpr NullableValue null() noexcept
    {
        return NullableValue(NullTag{});
    }

    [[nodiscard]] static constexpr NullableValue value(T &&val) noexcept(
        std::is_nothrow_move_constructible_v<T>)
    {
        return NullableValue(std::forward<T>(val));
    }

    [[nodiscard]] static constexpr NullableValue value(const T &val) noexcept(
        std::is_nothrow_copy_constructible_v<T>)
    {
        return NullableValue(val);
    }

    template <
        typename U,
        typename = std::enable_if_t<!std::is_same_v<U, T> &&
                                    std::is_constructible_v<T, const U &>>>
    constexpr explicit(!std::is_convertible_v<const U &, T>)
        NullableValue(const NullableValue<U> &other) noexcept(
            std::is_nothrow_constructible_v<T, const U &>)
        : data_()
    {
        if (other.isAbsent())
        {
            data_.template emplace<std::monostate>();
        }
        else if (other.isNull())
        {
            data_.template emplace<NullTag>();
        }
        else
        {
            data_.template emplace<T>(other.value());
        }
    }

    template <typename U,
              typename = std::enable_if_t<!std::is_same_v<U, T> &&
                                          std::is_constructible_v<T, U &&>>>
    constexpr explicit(!std::is_convertible_v<U &&, T>)
        NullableValue(NullableValue<U> &&other) noexcept(
            std::is_nothrow_constructible_v<T, U &&>)
        : data_()
    {
        if (other.isAbsent())
        {
            data_.template emplace<std::monostate>();
        }
        else if (other.isNull())
        {
            data_.template emplace<NullTag>();
        }
        else
        {
            data_.template emplace<T>(std::move(other).value());
        }
    }

    [[nodiscard]] constexpr bool isAbsent() const noexcept
    {
        return std::holds_alternative<std::monostate>(data_);
    }

    [[nodiscard]] constexpr bool isNull() const noexcept
    {
        return std::holds_alternative<NullTag>(data_);
    }

    [[nodiscard]] constexpr bool hasValue() const noexcept
    {
        return std::holds_alternative<T>(data_);
    }

    template <typename D>
    [[nodiscard]] constexpr NullableValue<D> to() const
        noexcept(std::is_nothrow_constructible_v<D, const T &>)
    {
        return NullableValue<D>(*this);
    }

    [[nodiscard]] constexpr const T &value() const &
    {
        if (!hasValue())
        {
            throw std::bad_variant_access{};
        }
        return std::get<T>(data_);
    }

    [[nodiscard]] constexpr T &value() &
    {
        if (!hasValue())
        {
            throw std::bad_variant_access{};
        }
        return std::get<T>(data_);
    }

    [[nodiscard]] constexpr T &&value() &&
    {
        if (!hasValue())
        {
            throw std::bad_variant_access{};
        }
        return std::move(std::get<T>(data_));
    }

    [[nodiscard]] constexpr const T &operator*() const & noexcept
    {
        return *std::get_if<T>(&data_);
    }

    [[nodiscard]] constexpr T &operator*() & noexcept
    {
        return *std::get_if<T>(&data_);
    }

    [[nodiscard]] constexpr T &&operator*() && noexcept
    {
        return std::move(*std::get_if<T>(&data_));
    }

    [[nodiscard]] constexpr const T *operator->() const noexcept
    {
        return std::get_if<T>(&data_);
    }

    [[nodiscard]] constexpr T *operator->() noexcept
    {
        return std::get_if<T>(&data_);
    }

    [[nodiscard]] constexpr explicit operator bool() const noexcept
    {
        return hasValue();
    }

    template <typename U>
    [[nodiscard]] constexpr T valueOr(U &&defaultValue) const &
    {
        return hasValue() ? value()
                          : static_cast<T>(std::forward<U>(defaultValue));
    }

    template <typename U>
    [[nodiscard]] constexpr T valueOr(U &&defaultValue) &&
    {
        return hasValue() ? std::move(value())
                          : static_cast<T>(std::forward<U>(defaultValue));
    }

  private:
    struct NullTag
    {
    };

    std::variant<std::monostate, NullTag, T> data_{std::monostate{}};

    constexpr explicit NullableValue(std::monostate) noexcept
        : data_(std::monostate{})
    {
    }

    constexpr explicit NullableValue(NullTag) noexcept : data_(NullTag{})
    {
    }

    constexpr explicit NullableValue(const T &val) noexcept(
        std::is_nothrow_copy_constructible_v<T>)
        : data_(val)
    {
    }

    constexpr explicit NullableValue(T &&val) noexcept(
        std::is_nothrow_move_constructible_v<T>)
        : data_(std::move(val))
    {
    }
};

};  // namespace drogon_admin::util
