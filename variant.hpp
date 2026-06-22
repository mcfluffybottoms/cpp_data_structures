#pragma once
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace data_structs {

template <typename... Ts>
struct variant;

constexpr size_t variant_npos = -1;

class bad_get : public std::exception {
public:
    const char* what() const noexcept override
    {
        return "util::bad_get: invalid type access in variant.";
    }
};

namespace details {

    template <typename Visitor,
        typename T,
        typename U = std::decay_t<T>>
    decltype(auto) forward_to_visitor(Visitor&& visitor, T&& value)
    {
        if constexpr (std::is_invocable_v<Visitor, U&>) {
            return std::forward<Visitor>(visitor)(static_cast<U&>(value));
        } else if constexpr (std::is_invocable_v<Visitor, U&&>) {
            return std::forward<Visitor>(visitor)(static_cast<U&&>(value));
        } else if constexpr (std::is_invocable_v<Visitor, const U&>) {
            return std::forward<Visitor>(visitor)(static_cast<const U&>(value));
        } else if constexpr (std::is_invocable_v<Visitor, const U&&>) {
            return std::forward<Visitor>(visitor)(static_cast<const U&&>(value));
        } else if constexpr (std::is_invocable_v<Visitor, U>) {
            return std::forward<Visitor>(visitor)(static_cast<U>(value));
        } else if constexpr (std::is_invocable_v<Visitor, const U>) {
            return std::forward<Visitor>(visitor)(static_cast<const U>(value));
        } else {
            return std::forward<Visitor>(visitor)();
            ;
        }
    }

    template <typename U, typename First, typename... Rest>
    struct find_first_matching_type {
        using type = std::conditional_t<
            std::is_same_v<U, First>,
            First,
            typename find_first_matching_type<U, Rest...>::type>;
    };

    template <typename U, typename Last>
    struct find_first_matching_type<U, Last> {
        using type = std::conditional_t<
            std::is_same_v<U, Last>,
            Last,
            void>;
    };

    template <typename U, typename First, typename... Rest>
    struct find_first_convertible_type {
        using type = std::conditional_t<
            std::is_convertible_v<U, First>,
            First,
            typename find_first_convertible_type<U, Rest...>::type>;
    };

    template <typename U, typename Last>
    struct find_first_convertible_type<U, Last> {
        using type = std::conditional_t<
            std::is_convertible_v<U, Last>,
            Last,
            void>;
    };

    template <typename U, typename... Ts>
    using find_first_convertible_type_t = std::conditional_t<
        !std::is_same_v<typename find_first_matching_type<U, Ts...>::type, void>,
        typename find_first_matching_type<U, Ts...>::type,
        typename find_first_convertible_type<U, Ts...>::type>;

    template <typename...>
    struct max_size;

    template <typename T>
    struct max_size<T> {
        using type = T;
    };

    template <typename T1, typename T2, typename... Others>
    struct max_size<T1, T2, Others...> {
        using type = typename max_size<
            std::conditional_t<(sizeof(T1) >= sizeof(T2)), T1, T2>,
            Others...>::type;
    };

    template <typename... Ts>
    using max_size_t = typename max_size<Ts...>::type;

    template <typename...>
    struct max_align;

    template <typename T>
    struct max_align<T> {
        using type = T;
    };

    template <typename T1, typename T2, typename... Others>
    struct max_align<T1, T2, Others...> {
        using type = typename max_align<
            std::conditional_t<(alignof(T1) >= alignof(T2)), T1, T2>,
            Others...>::type;
    };

    template <typename... Ts>
    using max_align_t = typename max_align<Ts...>::type;

    template <std::size_t i, typename... Ts>
    struct get_type_id;

    template <std::size_t i, typename T, typename... Ts>
    struct get_type_id<i, T, Ts...> {
        using type = typename get_type_id<i - 1, Ts...>::type;
    };

    template <typename T, typename... Ts>
    struct get_type_id<0, T, Ts...> {
        using type = T;
    };

    template <std::size_t i>
    struct get_type_id<i> {
        using type = void;
    };

    template <std::size_t i, typename... Ts>
    using type_at_index_t = typename get_type_id<i, Ts...>::type;

    template <size_t all, typename T>
    static constexpr std::size_t find_type_index()
    {
        return all + 1;
    }

    template <size_t all, typename T, typename First, typename... Rest>
    static constexpr std::size_t find_type_index()
    {
        if constexpr (std::is_same_v<T, First>) {
            return all;
        } else {
            return find_type_index<all + 1, T, Rest...>();
        }
    }

    template <typename T, typename = void>
    struct is_pointer_like_impl : std::false_type { };

    template <typename T>
    struct is_pointer_like_impl<T*, void> : std::true_type { };

    template <template <typename, typename...> class Ptr, typename T,
        typename... Args>
    struct is_pointer_like_impl<
        Ptr<T, Args...>,
        std::void_t<decltype(std::declval<Ptr<T, Args...>>().operator->()),
            decltype(std::declval<Ptr<T, Args...>>().get()),
            decltype(static_cast<bool>(std::declval<Ptr<T, Args...>>()))>>
        : std::true_type { };

    template <typename T>
    struct is_pointer_like_impl<
        T, std::void_t<decltype(std::declval<T>().operator->()), decltype(*std::declval<T>()), decltype(static_cast<bool>(std::declval<T>()))>>
        : std::true_type { };

    template <typename T>
    struct is_pointer_like : is_pointer_like_impl<std::remove_cv_t<T>> { };

    template <typename T>
    inline constexpr bool is_pointer_like_v = is_pointer_like<T>::value;

} // namespace details

template <typename... Ts>
struct variant {
    using Storage = std::aligned_storage_t<sizeof(details::max_size_t<Ts...>),
        alignof(details::max_align_t<Ts...>)>;

    variant() noexcept
        : type_index(variant_npos)
    {
    }

    variant(const variant& other)
        : type_index(other.type_index)
    {
        if (!other.empty())
            other.copy_construct_to(*this);
    }

    variant(variant&& other) noexcept
        : type_index(other.type_index)
    {
        if (!other.empty())
            other.move_construct_to(*this);
    }

    variant& operator=(const variant& other)
    {
        if (this != &other) {
            if (other.empty()) {
                clear();
                return *this;
            }
            variant temp(other);
            swap(temp);
        }
        return *this;
    }

    variant& operator=(variant&& other) noexcept
    {
        if (this != &other) {
            clear();
            other.move_construct_to(*this);
            type_index = other.type_index;
            other.clear();
        }
        return *this;
    }

    template <
        typename T, typename U = std::decay_t<T>,
        typename = std::enable_if_t<(std::is_convertible_v<U, Ts> || ...)>>
    variant& operator=(T&& value) noexcept(std::is_nothrow_constructible_v<T>)
    {
        using type = details::find_first_convertible_type_t<U, Ts...>;
        constexpr size_t idx = details::find_type_index<0, type, Ts...>();
        if (index() == idx) {
            *reinterpret_cast<type*>(&storage) = std::forward<T>(value);
        } else {
            construct<type>(std::forward<T>(value));
            type_index = idx;
        }
        return *this;
    }

    template <
        typename T, typename U = std::decay_t<T>,
        typename = std::enable_if_t<(std::is_convertible_v<U, Ts> || ...)>>
    variant& operator=(const T& value)
    {
        using type = details::find_first_convertible_type_t<U, Ts...>;
        constexpr size_t idx = details::find_type_index<0, type, Ts...>();
        try {
            if (index() == idx) {
                *reinterpret_cast<type*>(&storage) = value;
            } else {
                construct<type>(value);
                type_index = idx;
            }
        } catch (...) {
            throw;
        }
        return *this;
    }

    template <
        typename T, typename U = std::decay_t<T>,
        typename = std::enable_if_t<(std::is_convertible_v<U, Ts> || ...)>>
    variant(T&& value) noexcept(std::is_nothrow_constructible_v<T>)
    {
        using type = details::find_first_convertible_type_t<U, Ts...>;
        construct<type>(std::forward<T>(value));
    }

    template <
        typename T, typename U = std::decay_t<T>,
        typename = std::enable_if_t<(std::is_convertible_v<U, Ts> || ...)>>
    explicit variant(const T& value)
    {
        using type = details::find_first_convertible_type_t<U, Ts...>;
        construct<type>(value);
    }

    ~variant()
    {
        clear();
    }

    size_t index() const noexcept { return type_index; }

    void swap(variant& rhs) noexcept
    {
        if (this != &rhs) {
            variant temp(std::move(*this));
            *this = std::move(rhs);
            rhs = std::move(temp);
        }
    }

    bool empty() const noexcept { return type_index == variant_npos; }

    void clear() noexcept
    {
        if (!empty()) {
            destroy_current();
            type_index = variant_npos;
        }
    }

    template <typename T>
    std::enable_if_t<std::is_rvalue_reference_v<T>, T&&> get() &&
    {
        constexpr size_t idx = details::find_type_index<0, T, Ts...>();
        if (type_index != idx)
            throw bad_get();
        return std::move(
            *reinterpret_cast<std::remove_reference_t<T>*>(&storage));
    }

    template <typename T>
    std::enable_if_t<!std::is_rvalue_reference_v<T>, T&> get() &
    {
        constexpr size_t idx = details::find_type_index<0, T, Ts...>();
        if (type_index != idx)
            throw bad_get();
        return *reinterpret_cast<T*>(&storage);
    }

    template <typename T>
    std::enable_if_t<!std::is_rvalue_reference_v<T>, const T&> get() const&
    {
        constexpr size_t idx = details::find_type_index<0, T, Ts...>();
        if (type_index != idx)
            throw bad_get();
        return *reinterpret_cast<const T*>(&storage);
    }

    template <typename T>
    T* get_if() noexcept
    {
        constexpr size_t idx = details::find_type_index<0, T, Ts...>();
        if (type_index != idx) {
            return nullptr;
        }
        return reinterpret_cast<T*>(&storage);
    }

    // Const overload
    template <typename T>
    const T* get_if() const noexcept
    {
        constexpr size_t idx = details::find_type_index<0, T, Ts...>();
        if (type_index != idx)
            return nullptr;
        return reinterpret_cast<const T*>(&storage);
    }
    // template <typename T>
    // T get() = delete;

    template <size_t I>
    details::type_at_index_t<I, Ts...>& get() &
    {
        if (type_index != I)
            throw bad_get();
        return *reinterpret_cast<details::type_at_index_t<I, Ts...>*>(&storage);
    }

    template <size_t I>
    const details::type_at_index_t<I, Ts...>& get() const&
    {
        if (type_index != I)
            throw bad_get();
        return *reinterpret_cast<const details::type_at_index_t<I, Ts...>*>(&storage);
    }

    template <size_t I>
    details::type_at_index_t<I, Ts...>* get_if() noexcept
    {
        return (type_index == I)
            ? reinterpret_cast<details::type_at_index_t<I, Ts...>*>(&storage)
            : nullptr;
    }

    template <size_t I>
    const details::type_at_index_t<I, Ts...>* get_if() const noexcept
    {
        return (type_index == I)
            ? reinterpret_cast<const details::type_at_index_t<I, Ts...>*>(&storage)
            : nullptr;
    }

    template <std::size_t I = 0, typename Visitor>
    decltype(auto) visit_impl(Visitor&& visitor)
    {
        using T = details::type_at_index_t<I, Ts...>;
        if constexpr (std::is_same_v<T, void>) {
            return visitor();
        } else {
            if (index() == I) {
                return details::forward_to_visitor(std::forward<Visitor>(visitor), (*reinterpret_cast<T*>(&storage)));
            } else {
                return visit_impl<I + 1, Visitor>(std::forward<Visitor>(visitor));
            }
        }
    }

    template <std::size_t I = 0, typename Visitor>
    decltype(auto) visit_impl(Visitor&& visitor) const
    {
        using T = details::type_at_index_t<I, Ts...>;
        if constexpr (std::is_same_v<T, void>) {
            return visitor();
        } else {
            if (index() == I) {
                return std::forward<Visitor>(visitor)(
                    std::forward<const T>(*reinterpret_cast<const T*>(&storage)));
            } else {
                return visit_impl<I + 1, Visitor>(std::forward<Visitor>(visitor));
            }
        }
    }

private:
    Storage storage;
    size_t type_index;

    template <typename T, typename... Args>
    void construct(Args&&... args)
    {
        Storage temp_storage;
        try {
            new (&temp_storage) T(std::forward<Args>(args)...);
            new (&storage) T(std::move(*reinterpret_cast<T*>(&temp_storage)));
            type_index = details::find_type_index<0, T, Ts...>();
        } catch (...) {
            throw;
        }
    }

    void destroy_current()
    {
        using destroy_fn_t = void (*)(void*);
        static constexpr destroy_fn_t destroy_fns[] = {
            [](void* ptr) { reinterpret_cast<Ts*>(ptr)->~Ts(); }...
        };
        destroy_fns[type_index](&storage);
    }

    void copy_construct_to(variant& dest) const
    {
        if (empty())
            return;
        using copy_fn_t = void (*)(const void*, void*);
        static constexpr copy_fn_t copy_fns[] = {
            [](const void* src, void* dst) {
                new (dst) Ts(*reinterpret_cast<const Ts*>(src));
            }...
        };
        try {
            copy_fns[type_index](&storage, &dest.storage);
            dest.type_index = type_index;
        } catch (...) {
            dest.clear();
            throw;
        }
    }

    void move_construct_to(variant& dest)
    {
        if (empty())
            return;
        using move_fn_t = void (*)(void*, void*);
        static constexpr move_fn_t move_fns[] = {
            [](void* src, void* dst) {
                new (dst) Ts(std::move(*reinterpret_cast<Ts*>(src)));
            }...
        };
        move_fns[type_index](&storage, &dest.storage);
        dest.type_index = type_index;
    }
};

//----------------------------

template <typename T, typename... Ts>
decltype(auto) get(const variant<Ts...>& v)
{
    if constexpr (details::is_pointer_like_v<T>) {
        return *(v.template get_if<T>());
    } else {
        return v.template get<T>();
    }
}

template <typename T, typename... Ts>
decltype(auto) get(variant<Ts...>&& v)
{
    if constexpr (details::is_pointer_like_v<T>) {
        return std::move(*std::move(v).template get_if<T>());
    } else {
        return std::move(v).template get<T>();
    }
}

template <typename T, typename... Ts>
decltype(auto) get(variant<Ts...>* v)
{
    return v ? v->template get_if<T>() : nullptr;
}

template <typename T, typename... Ts>
decltype(auto) get(variant<Ts...> const* v)
{
    return v ? v->template get_if<T>() : nullptr;
}

template <size_t I, typename... Ts>
decltype(auto) get(variant<Ts...>& v)
{
    return v.template get<I>();
}

template <size_t I, typename... Ts>
decltype(auto) get(const variant<Ts...>& v)
{
    return v.template get<I>();
}

template <size_t I, typename... Ts>
decltype(auto) get(variant<Ts...>&& v)
{
    return std::move(v.template get<I>());
}

template <size_t I, typename... Ts>
auto get(variant<Ts...>* v) -> decltype(v->template get_if<I>())
{
    return v ? v->template get_if<I>() : nullptr;
}

template <size_t I, typename... Ts>
auto get(const variant<Ts...>* v) -> decltype(v->template get_if<I>())
{
    return v ? v->template get_if<I>() : nullptr;
}

//----------------------------

template <typename... Ts>
void swap(variant<Ts...>& lhs, variant<Ts...>& rhs) noexcept
{
    variant<Ts...> temp = std::move(lhs);
    lhs = std::move(rhs);
    rhs = std::move(temp);
}

template <typename Visitor, typename... Ts>
decltype(auto) apply_visitor(Visitor&& visitor, variant<Ts...>& var)
{
    return var.visit_impl(std::forward<Visitor>(visitor));
}

template <typename Visitor, typename... Ts>
decltype(auto) apply_visitor(Visitor&& visitor, const variant<Ts...>& var)
{
    return var.visit_impl(std::forward<Visitor>(visitor));
}

template <typename Visitor, typename... Ts>
decltype(auto) apply_visitor(Visitor&& visitor, variant<Ts...>&& var)
{
    return var.visit_impl(std::forward<Visitor>(visitor));
}

} // namespace util