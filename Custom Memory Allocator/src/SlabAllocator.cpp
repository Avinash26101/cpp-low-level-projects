#include "SlabAllocator.h"

#include "AllocatorUtils.h"

#include <algorithm>
#include <stdexcept>

SlabAllocator::SlabAllocator(std::size_t blocksPerPage)
    : blocksPerPage_(blocksPerPage) {
    if (blocksPerPage_ == 0) {
        throw std::invalid_argument("blocksPerPage must be greater than zero");
    }
}

void* SlabAllocator::allocate(std::size_t size) {
    if (size == 0) {
        return nullptr;
    }
    return poolForSize(size)->allocate();
}

void SlabAllocator::deallocate(void* pointer) {
    if (pointer == nullptr) {
        return;
    }

    MemoryPool* owner = findOwner(pointer);
    if (owner == nullptr) {
        throw std::invalid_argument("pointer does not belong to slab allocator");
    }
    owner->deallocate(pointer);
}

std::size_t SlabAllocator::classSizeFor(std::size_t size) const {
    const std::size_t minimum = 8;
    return mem::alignUp(std::max(size, minimum), mem::defaultAlignment);
}

std::size_t SlabAllocator::slabCount() const {
    return slabs_.size();
}

MemoryPool* SlabAllocator::poolForSize(std::size_t size) {
    const std::size_t classSize = classSizeFor(size);
    for (Slab& slab : slabs_) {
        if (slab.classSize == classSize) {
            return slab.pool.get();
        }
    }

    auto pool = std::make_unique<MemoryPool>(classSize, blocksPerPage_);
    MemoryPool* raw = pool.get();
    slabs_.push_back(Slab{classSize, std::move(pool)});
    return raw;
}

MemoryPool* SlabAllocator::findOwner(void* pointer) {
    for (Slab& slab : slabs_) {
        if (slab.pool->owns(pointer)) {
            return slab.pool.get();
        }
    }
    return nullptr;
}
