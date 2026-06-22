#pragma once
#include <new>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <exception>
#include <stdexcept>

namespace data_structs {

    template<class T>
    class Vector {
        using size_type = std::size_t;

        static T *create_storage(size_type count) {
            return static_cast<T*>(::operator new [](count * sizeof(T)));
        }

    public:
        Vector(size_type count, const T &value)
                : begin_(create_storage(count)), end_(begin_ + count), capacity_(count) {
                    for(size_type i = 0; i < count; i++){
                        new (begin_ + i) T(value);
                    }
                }

        ~Vector(){
            for(T* ptr = begin_; ptr != end_; ptr++){
                ptr->~T();
            }
            ::operator delete [](begin_);
        }
        
        // Implement this method with a strong exception safety guarantee + annotate with noexcept
        void push_back(const T &value) noexcept(std::is_nothrow_copy_constructible_v<T>) {
            if (size() == capacity_){
                size_type new_capacity = capacity_ ? capacity_ * 2 : 1;
                T *new_storage = create_storage(new_capacity);
                if constexpr(!std::is_nothrow_copy_constructible_v<T>){
                    try{
                        for(size_type i = 0; i < size(); i++){
                            new (new_storage + i) T(std::move_if_noexcept(begin_[i]));
                            begin_[i].~T();
                        }
                        ::operator delete [](begin_);
                        begin_ = new_storage;
                        end_ = begin_ + capacity_;
                        capacity_ = new_capacity;
                    }catch(...){
                        ::operator delete [](new_storage);
                        throw;
                    }
                }else{
                    for(size_type i = 0; i < size(); i++){
                        new (new_storage + i) T(std::move_if_noexcept(begin_[i]));
                        begin_[i].~T();
                    }
                    ::operator delete [](begin_);
                    begin_ = new_storage;
                    end_ = begin_ + capacity_;
                    capacity_ = new_capacity;
                }
            } 
            new (end_) T(value);
            end_++;
        }

        // implement + annotate
        size_type size() const noexcept {
            return static_cast<size_type>(end_ - begin_);
        }
        void pop_back() noexcept {
            if(size() > 0){
                (--end_)->~T();
                //end_--;
            }
        }

    private:
        Vector(const Vector &) = delete;
        Vector(Vector &&) noexcept = delete;

        Vector &operator=(const Vector &) = delete;
        Vector &operator=(Vector &&) noexcept = delete;

    private:
        T *begin_ = nullptr;
        T *end_ = nullptr;
        size_t capacity_ = 0;
    };

}
