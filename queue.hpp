#pragma once
#include <algorithm>
#include <iterator>
#include <memory>
#include <utility>

namespace data_structs {

template <typename T>
class queue {
    struct base_fifo;

public:
    struct iterator;
    struct const_iterator;

    queue() = default;

    queue(const queue& other)
        : q(other.q ? other.q->copy() : nullptr)
    {
    }

    queue& operator=(const queue& other)
    {
        if (this == &other)
            return *this;
        queue(other).swap(*this);
        return *this;
    }

    ~queue() { clear(); }

    void clear() { q.reset(); }

    queue(queue&& other) noexcept
    {
        other.swap(*this);
        other.clear();
    }

    queue& operator=(queue&& other) noexcept
    {
        if (this == &other)
            return *this;
        other.swap(*this);
        other.clear();
        return *this;
    }

    void push(const T& v)
    {
        auto new_node = std::make_unique<fifo>(v);
        if (!q) {
            q = std::move(new_node);
        } else {
            auto* current = static_cast<fifo*>(q.get());
            while (current->next) {
                current = static_cast<fifo*>(current->next.get());
            }
            current->next = std::move(new_node);
        }
    }

    void push(T&& v)
    {
        auto new_node = std::make_unique<fifo>(std::move(v));
        if (!q) {
            q = std::move(new_node);
        } else {
            auto* current = static_cast<fifo*>(q.get());
            while (current->next) {
                current = static_cast<fifo*>(current->next.get());
            }
            current->next = std::move(new_node);
        }
    }

    void pop()
    {
        if (q) {
            q = std::move(static_cast<fifo*>(q.get())->next);
        }
    }

    const T& front() const { return static_cast<fifo*>(q.get())->v; }

    size_t size() const noexcept
    {
        size_t count = 0;
        auto* current = q.get();
        while (current) {
            ++count;
            current = static_cast<fifo*>(current)->next.get();
        }
        return count;
    }

    struct iterator {
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        friend struct const_iterator;

        iterator(base_fifo* current = nullptr)
            : current(current)
        {
        }

        reference operator*() const { return static_cast<fifo*>(current)->v; }

        pointer operator->() const { return &static_cast<fifo*>(current)->v; }

        operator const_iterator() const
        {
            return const_iterator(current);
        }

        iterator& operator++()
        {
            if (current) {
                current = static_cast<fifo*>(current)->next.get();
            }
            return *this;
        }

        iterator operator++(int)
        {
            iterator temp = *this;
            ++(*this);
            return temp;
        }

        bool operator==(const const_iterator& other) const
        {
            return current == other.current;
        }

        bool operator==(const iterator& other) const
        {
            return current == other.current;
        }

        bool operator!=(const const_iterator& other) const
        {
            return !(*this == other);
        }

        bool operator!=(const iterator& other) const
        {
            return !(*this == other);
        }

    private:
        base_fifo* current;
    };

    struct const_iterator {
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        friend struct iterator;

        const_iterator(const base_fifo* current = nullptr)
            : current(current)
        {
        }

        reference operator*() const
        {
            return static_cast<const fifo*>(current)->v;
        }

        pointer operator->() const
        {
            return &static_cast<const fifo*>(current)->v;
        }

        const_iterator& operator++()
        {
            if (current) {
                current = static_cast<const fifo*>(current)->next.get();
            }
            return *this;
        }

        const_iterator operator++(int)
        {
            const_iterator temp = *this;
            ++(*this);
            return temp;
        }

        bool operator==(const const_iterator& other) const
        {
            return current == other.current;
        }

        bool operator==(const iterator& other) const
        {
            return current == other.current;
        }

        bool operator!=(const const_iterator& other) const
        {
            return !(*this == other);
        }

        bool operator!=(const iterator& other) const
        {
            return !(*this == other);
        }

    private:
        const base_fifo* current;
    };

    iterator begin() { return iterator(q.get()); }

    iterator end() { return iterator(nullptr); }

    const_iterator begin() const { return const_iterator(q.get()); }

    const_iterator end() const { return const_iterator(nullptr); }

    const_iterator cbegin() const { return const_iterator(q.get()); }

    const_iterator cend() const { return const_iterator(nullptr); }

private:
    void swap(queue& other) noexcept { std::swap(q, other.q); }

    struct base_fifo {
        virtual ~base_fifo() = default;
        virtual std::unique_ptr<base_fifo> copy() const = 0;
    };

    struct fifo : base_fifo {
        fifo(const T& v)
            : v(v)
        {
        }
        fifo(T&& v)
            : v(std::move(v))
        {
        }

        std::unique_ptr<base_fifo> copy() const override
        {
            auto copy_fifo = std::make_unique<fifo>(v);
            if (next) {
                copy_fifo->next = next->copy();
            }
            return copy_fifo;
        }

        T v;
        std::unique_ptr<base_fifo> next;
    };

    std::unique_ptr<base_fifo> q;
};
}