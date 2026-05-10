#pragma once

#include "MemoryPool.h"

#include <cstddef>
#include <memory>
#include <vector>

class SlabAllocator {
public:
    explicit SlabAllocator(std::size_t blocksPerPage = 1024);

    SlabAllocator(const SlabAllocator&) = delete;
    SlabAllocator& operator=(const SlabAllocator&) = delete;

    void* allocate(std::size_t size);
    void deallocate(void* pointer);

    std::size_t classSizeFor(std::size_t size) const;
    std::size_t slabCount() const;

private:
    struct Slab {
        std::size_t classSize;
        std::unique_ptr<MemoryPool> pool;
    };

    MemoryPool* poolForSize(std::size_t size);
    MemoryPool* findOwner(void* pointer);

    std::size_t blocksPerPage_;
    std::vector<Slab> slabs_;
};
