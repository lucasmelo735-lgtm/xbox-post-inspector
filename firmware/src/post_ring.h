#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

// One producer (I2C callback/core 1), one consumer (core 0).
// Neither core ever resets the other core's cursor.
template<class T, uint32_t N>
class PostRing {
    static_assert(N > 0 && (N & (N - 1)) == 0 && N < 0x80000000u, "power-of-two capacity");
    T data_[N]{};
    std::atomic<uint32_t> head_{0}, tail_{0}, dropped_{0};
public:
    bool push(const T& value) {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) >= N) {
            dropped_.store(dropped_.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
            return false;
        }
        data_[h & (N - 1)] = value;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool peek(uint32_t offset, T& value) const {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (offset >= head_.load(std::memory_order_acquire) - t) return false;
        value = data_[(t + offset) & (N - 1)];
        return true;
    }
    bool pop(T& value) {
        if (!peek(0, value)) return false;
        tail_.store(tail_.load(std::memory_order_relaxed) + 1, std::memory_order_release);
        return true;
    }
    uint32_t dropped() const { return dropped_.load(std::memory_order_relaxed); }
    bool empty() const { return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_relaxed); }
};

// ACKs are accepted only for an event in the currently transmitted prefix.
class AckWindow {
    uint32_t sent_ = 0;
public:
    uint32_t sent() const { return sent_; }
    void reset() { sent_ = 0; }
    void markSent() { ++sent_; }
    template<class T, class Peek, class Pop>
    bool acknowledge(uint32_t sequence, Peek peek, Pop pop) {
        T event{};
        for (uint32_t i=0; i<sent_; ++i) {
            if (!peek(i, event)) return false;
            if (event.sequence == sequence) {
                for (uint32_t j=0; j<=i; ++j) {
                    if (!pop(event)) return false;
                }
                sent_ -= i+1;
                return true;
            }
        }
        return false;
    }
};
