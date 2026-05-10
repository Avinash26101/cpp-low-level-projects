#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <utility>
#include <vector>

template <typename T>
class LockFreeQueue {
public:
    explicit LockFreeQueue(std::size_t capacity)
        : capacity_(roundUpPowerOfTwo(capacity)),
          mask_(capacity_ - 1),
          buffer_(capacity_),
          enqueuePos_(0),
          dequeuePos_(0) {
        for (std::size_t i = 0; i < capacity_; ++i) {
            buffer_[i].sequence.store(i, std::memory_order_relaxed);
        }
    }

    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;

    bool tryPush(T value) {
        Cell* cell = nullptr;
        std::size_t pos = enqueuePos_.load(std::memory_order_relaxed);

        while (true) {
            cell = &buffer_[pos & mask_];
            const std::size_t seq = cell->sequence.load(std::memory_order_acquire);
            const intptr_t diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos);

            if (diff == 0) {
                if (enqueuePos_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed, std::memory_order_relaxed)) {
                    break;
                }
            } else if (diff < 0) {
                return false;
            } else {
                pos = enqueuePos_.load(std::memory_order_relaxed);
            }
        }

        cell->value = std::move(value);
        cell->sequence.store(pos + 1, std::memory_order_release);
        return true;
    }

    bool tryPop(T& value) {
        Cell* cell = nullptr;
        std::size_t pos = dequeuePos_.load(std::memory_order_relaxed);

        while (true) {
            cell = &buffer_[pos & mask_];
            const std::size_t seq = cell->sequence.load(std::memory_order_acquire);
            const intptr_t diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos + 1);

            if (diff == 0) {
                if (dequeuePos_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed, std::memory_order_relaxed)) {
                    break;
                }
            } else if (diff < 0) {
                return false;
            } else {
                pos = dequeuePos_.load(std::memory_order_relaxed);
            }
        }

        value = std::move(cell->value);
        cell->sequence.store(pos + capacity_, std::memory_order_release);
        return true;
    }

private:
    struct Cell {
        std::atomic<std::size_t> sequence;
        T value;
    };

    static std::size_t roundUpPowerOfTwo(std::size_t value) {
        std::size_t result = 1;
        while (result < value) {
            result <<= 1;
        }
        return result;
    }

    const std::size_t capacity_;
    const std::size_t mask_;
    std::vector<Cell> buffer_;
    alignas(64) std::atomic<std::size_t> enqueuePos_;
    alignas(64) std::atomic<std::size_t> dequeuePos_;
};
