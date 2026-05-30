#include "SmallObjectAllocator.h"

#include "AllocatorUtils.h"

#include <new>

SmallObjectAllocator::SmallObjectAllocator(std::size_t blocksPerPage)
    : blocksPerPage_(blocksPerPage) {}

void* SmallObjectAllocator::allocate(std::size_t size) {
    if (size == 0) {
        return nullptr;
    }

    const std::size_t classSize = classSizeFor(size);
    if (classSize == 0) {
        auto* header = static_cast<AllocationHeader*>(
            ::operator new(sizeof(AllocationHeader) + size, std::align_val_t(mem::defaultAlignment)));
        header->owner = nullptr;
        header->requestedSize = size;
        return header + 1;
    }

    MemoryPool* pool = poolForClass(classSize);
    auto* header = static_cast<AllocationHeader*>(pool->allocate());
    header->owner = pool;
    header->requestedSize = size;
    return header + 1;
}

void SmallObjectAllocator::deallocate(void* pointer) {
    if (pointer == nullptr) {
        return;
    }

    auto* header = static_cast<AllocationHeader*>(pointer) - 1;
    if (header->owner == nullptr) {
        ::operator delete(header, std::align_val_t(mem::defaultAlignment));
        return;
    }

    header->owner->deallocateUnchecked(header);
}

std::size_t SmallObjectAllocator::classSizeFor(std::size_t size) const {
    const std::size_t required = size + sizeof(AllocationHeader);
    for (std::size_t classSize : sizeClasses_) {
        if (required <= classSize) {
            return classSize;
        }
    }
    return 0;
}

std::size_t SmallObjectAllocator::maxSmallObjectSize() const {
    return sizeClasses_.back() - sizeof(AllocationHeader);
}

MemoryPool* SmallObjectAllocator::poolForClass(std::size_t classSize) {
    for (std::size_t i = 0; i < sizeClasses_.size(); ++i) {
        if (sizeClasses_[i] != classSize) {
            continue;
        }

        if (!pools_[i]) {
            pools_[i] = std::make_unique<MemoryPool>(classSize, blocksPerPage_);
        }
        return pools_[i].get();
    }
    return nullptr;
}
