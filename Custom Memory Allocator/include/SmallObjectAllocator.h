#pragma once

#include "MemoryPool.h"

#include <array>
#include <cstddef>
#include <memory>

class SmallObjectAllocator {
public:
    explicit SmallObjectAllocator(std::size_t blocksPerPage = 4096);

    SmallObjectAllocator(const SmallObjectAllocator&) = delete;
    SmallObjectAllocator& operator=(const SmallObjectAllocator&) = delete;

    void* allocate(std::size_t size);
    void deallocate(void* pointer);

    std::size_t classSizeFor(std::size_t size) const;
    std::size_t maxSmallObjectSize() const;

private:
    struct AllocationHeader {
        MemoryPool* owner;
        std::size_t requestedSize;
    };

    static constexpr std::array<std::size_t, 8> sizeClasses_{
        8, 16, 32, 64, 128, 256, 512, 1024
    };

    MemoryPool* poolForClass(std::size_t classSize);

    std::size_t blocksPerPage_;
    std::array<std::unique_ptr<MemoryPool>, sizeClasses_.size()> pools_;
};
