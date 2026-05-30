#pragma once

#include "SmallObjectAllocator.h"

#include <cstddef>
#include <mutex>

class ThreadSafeSmallObjectAllocator {
public:
    explicit ThreadSafeSmallObjectAllocator(std::size_t blocksPerPage = 4096)
        : allocator_(blocksPerPage) {}

    void* allocate(std::size_t size) {
        std::lock_guard<std::mutex> lock(mutex_);
        return allocator_.allocate(size);
    }

    void deallocate(void* pointer) {
        std::lock_guard<std::mutex> lock(mutex_);
        allocator_.deallocate(pointer);
    }

private:
    std::mutex mutex_;
    SmallObjectAllocator allocator_;
};
