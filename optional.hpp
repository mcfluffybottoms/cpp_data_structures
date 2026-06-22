#pragma once
#include <memory>
#include <utility>

namespace data_structs {

template <typename T>
class optional {
private:
    struct empty_byte { };
    union {
        T val;
        empty_byte empty_ {};
    };
    bool present;

public:
    constexpr optional() noexcept
        : present(false)
    {
    }

    constexpr ~optional() { reset(); }

    constexpr optional(const optional& other)
    {
        if (other.present) {
            present = true;
            std::construct_at(std::addressof(val), other.val);
        } else {
            present = false;
        }
    }

    constexpr optional(optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
    {
        if (other.present) {
            present = true;
            std::construct_at(std::addressof(val), std::move(other.val));
            // other.reset();
        } else {
            present = false;
        }
    }

    constexpr optional(const T& item)
        : present(true)
    {
        std::construct_at(std::addressof(val), item);
    }

    constexpr optional(T&& item) noexcept
        : present(true)
    {
        std::construct_at(std::addressof(val), std::move(item));
    }

    constexpr optional& operator=(const optional& other)
    {
        if (this != &other) {
            if (other.present) {
                if (present) {
                    val = other.val;
                } else {
                    std::construct_at(std::addressof(val), other.val);
                    present = true;
                }
            } else {
                reset();
            }
        }
        return *this;
    }

    constexpr optional& operator=(optional&& other) noexcept
    {
        if (this != &other) {
            if (other.present) {
                if (present) {
                    val = std::move(other.val);
                } else {
                    std::construct_at(std::addressof(val), std::move(other.val));
                    present = true;
                }
                // other.reset(); //OPTIONAL DOESNT MAKE ONE EMPTY
            } else {
                reset();
            }
        }
        return *this;
    }

    constexpr optional& operator=(const T& item)
    {
        if (present) {
            val = item;
        } else {
            std::construct_at(std::addressof(val), item);
            present = true;
        }
        return *this;
    }

    constexpr optional& operator=(T&& item) noexcept
    {
        if (present) {
            val = std::move(item);
        } else {
            std::construct_at(std::addressof(val), std::move(item));
            present = true;
        }
        return *this;
    }

    constexpr bool has_value() const noexcept { return present; }

    constexpr explicit operator bool() const noexcept { return present; }

    constexpr T& value()
    {
        return val;
    }

    constexpr const T& value() const
    {
        return val;
    }

    constexpr T& operator*() { return value(); }
    constexpr const T& operator*() const { return value(); }
    constexpr T* operator->() { return &value(); }
    constexpr const T* operator->() const { return &value(); }

    constexpr bool operator==(const optional& other) const
    {
        return (present == other.present) && (!present || val == other.val);
    }

    template <typename U>
    constexpr bool operator==(const U& item) const
    {
        return present && val == item;
    }

    constexpr T value_or(T&& default_value) const
    {
        return present ? val : std::move(default_value);
    }

    constexpr void reset()
    {
        if (present) {
            val.~T();
            present = false;
        }
    }
};

}
