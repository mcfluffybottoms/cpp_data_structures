#pragma once
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace data_structs
{
     template <typename T, typename C = std::less<T>>
    struct priority_queue{
        priority_queue() = default;
        priority_queue(const priority_queue &other) = default;
        explicit priority_queue(const C& comp): comparator(comp){}
        priority_queue& operator=(const priority_queue& pq) = default;
        ~priority_queue() = default;

        void push(const T& value){
            heap.push_back(value);
            std::push_heap(heap.begin(), heap.end(), comparator);
        }

        void pop(){
            if(heap.empty()){
                throw std::runtime_error("nah");
            }
            std::pop_heap(heap.begin(), heap.end(), comparator);
            heap.pop_back();
        }
        
        const T& front() const{
            if(heap.empty()){
                throw std::runtime_error("nah");
            }
            return heap.front();
        }
        
        size_t size() const noexcept{
            return heap.size();
        }

    private:
        C comparator;
        std::vector<T> heap; 
    };
}