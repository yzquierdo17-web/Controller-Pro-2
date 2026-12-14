#pragma once
#include <array>
#include <atomic>
#include <cstddef>
namespace cp {
// Single writer, any number of readers. Values are atomics so the overlay thread
// can read while the input loop writes.
template<typename T,std::size_t N>
class RingBuffer {
public:
    void push(T v){
        std::size_t h=(head_.load(std::memory_order_relaxed)+1)%N;
        data_[h].store(v,std::memory_order_relaxed);
        head_.store(h,std::memory_order_release);
    }
    // Oldest first, newest last.
    void snapshot(std::array<T,N>& out)const{
        std::size_t h=head_.load(std::memory_order_acquire);
        for(std::size_t i=0;i<N;++i)out[i]=data_[(h+1+i)%N].load(std::memory_order_relaxed);
    }
    static constexpr std::size_t capacity=N;
private:
    std::array<std::atomic<T>,N> data_{};
    std::atomic<std::size_t> head_{0};
};
}
