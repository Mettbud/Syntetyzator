// Kolejka bez blokad: jeden producent (rdzeń 0) -> jeden konsument (rdzeń 1).
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

template <typename T, size_t N>
class SpscQueue {
    static_assert((N & (N - 1)) == 0, "N musi być potęgą 2");

public:
    bool push(const T& v) {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == N) return false;
        buf_[h & (N - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& v) {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        v = buf_[t & (N - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }

private:
    std::atomic<uint32_t> head_{0};
    std::atomic<uint32_t> tail_{0};
    T buf_[N];
};
