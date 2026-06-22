#pragma once
#include <exception>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace data_structs {

class bad_whatever_cast : public std::bad_cast {
public:
    const char* what() const noexcept override { return "Bad whatever cast."; }
};

class whatever {
public:
    whatever() noexcept
        : obj(nullptr)
    {
    }

    template <typename T>
    whatever(const T& t)
        : obj(new holder<typename std::decay<T>::type>(t))
    {
    }

    template <typename T>
    whatever(T* t)
        : obj(new holder<typename std::decay<T*>::type>(t))
    {
    }

    whatever(const whatever& other)
        : obj(other.obj ? other.obj->copy() : nullptr)
    {
    }

    whatever& operator=(const whatever& other)
    {
        if (this != &other) {
            clear();
            if (other.obj) {
                obj = other.obj->copy();
            }
        }
        return *this;
    }

    template <typename T>
    whatever& operator=(const T& other)
    {
        clear();
        obj = new holder<typename std::decay<T>::type>(other);
        return *this;
    }

    template <typename T>
    whatever& operator=(T* other)
    {
        clear();
        obj = new holder<typename std::decay<T*>::type>(other);
        return *this;
    }

    ~whatever() { clear(); }

    bool empty() const noexcept { return obj == nullptr; }

    void clear() noexcept
    {
        delete obj;
        obj = nullptr;
    }

    template <typename T>
    T* cast() noexcept
    {
        if (!obj || obj->type_info() != typeid(T)) {
            return nullptr;
        }
        return &static_cast<holder<T>*>(obj)->value;
    }

    template <typename T>
    const T* cast() const noexcept
    {
        if (!obj || obj->type_info() != typeid(T)) {
            return nullptr;
        }
        return &static_cast<const holder<T>*>(obj)->value;
    }

    void swap(whatever& other) noexcept { std::swap(obj, other.obj); }

private:
    struct base_holder {
        virtual ~base_holder() = default;
        virtual const std::type_info& type_info() const = 0;
        virtual base_holder* copy() const = 0;
    };

    template <typename T>
    struct holder : base_holder {
        holder(const T& t)
            : value(t)
        {
        }
        const std::type_info& type_info() const override { return typeid(T); }
        base_holder* copy() const override { return new holder(value); }
        T value;
    };

    base_holder* obj;
};

template <typename T>
const T* whatever_cast(const whatever* t)
{
    if (!t)
        return nullptr;
    return t->cast<T>();
}

template <typename T>
T* whatever_cast(whatever* t)
{
    if (!t)
        return nullptr;
    return t->cast<T>();
}

template <typename T>
T whatever_cast(whatever& t)
{
    if (auto val = t.cast<typename std::decay<T>::type>()) {
        return *val;
    }
    throw bad_whatever_cast();
}

template <typename T>
T whatever_cast(const whatever& t)
{
    if (auto val = t.cast<typename std::decay<T>::type>()) {
        return *val;
    }
    throw bad_whatever_cast();
}

void swap(whatever& l, whatever& r) noexcept { l.swap(r); }

} // namespace utils
