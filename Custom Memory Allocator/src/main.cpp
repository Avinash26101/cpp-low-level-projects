#include "FreeListAllocator.h"
#include "MemoryPool.h"
#include "SmallObjectAllocator.h"
#include "SlabAllocator.h"

#include <cstring>
#include <iostream>
#include <string>

namespace {
void printStats(const FreeListAllocator::Stats& stats) {
    std::cout << "heap_size: " << stats.heapSize << '\n';
    std::cout << "used_bytes: " << stats.usedBytes << '\n';
    std::cout << "free_bytes: " << stats.freeBytes << '\n';
    std::cout << "allocations: " << stats.allocationCount << '\n';
    std::cout << "free_blocks: " << stats.freeBlockCount << '\n';
    std::cout << "largest_free_block: " << stats.largestFreeBlock << '\n';
    std::cout << "external_fragmentation: " << stats.externalFragmentation << '\n';
}
}

int main() {
    std::cout << "Free-list allocator demo\n";
    FreeListAllocator allocator(1024 * 1024);

    void* first = allocator.allocate(128);
    void* second = allocator.allocate(256);
    void* third = allocator.allocate(64);

    std::strcpy(static_cast<char*>(first), "custom allocator");
    std::cout << "first_payload: " << static_cast<char*>(first) << '\n';

    allocator.deallocate(second);
    allocator.deallocate(first);
    allocator.deallocate(third);
    printStats(allocator.stats());

    std::cout << "\nMemory pool demo\n";
    MemoryPool pool(sizeof(std::string), 16);
    void* storage = pool.allocate();
    auto* text = new (storage) std::string("placement new inside memory pool");
    std::cout << *text << '\n';
    text->~basic_string();
    pool.deallocate(text);
    std::cout << "pool_capacity: " << pool.capacity() << '\n';
    std::cout << "pool_used_blocks: " << pool.usedBlocks() << '\n';

    std::cout << "\nSlab allocator demo\n";
    SlabAllocator slabs(32);
    void* small = slabs.allocate(24);
    void* medium = slabs.allocate(80);
    std::cout << "slab_count: " << slabs.slabCount() << '\n';
    std::cout << "class_for_24: " << slabs.classSizeFor(24) << '\n';
    std::cout << "class_for_80: " << slabs.classSizeFor(80) << '\n';
    slabs.deallocate(small);
    slabs.deallocate(medium);

    std::cout << "\nSmall object allocator demo\n";
    SmallObjectAllocator smallObjects;
    void* bytes = smallObjects.allocate(48);
    std::memset(bytes, 7, 48);
    std::cout << "max_small_object_size: " << smallObjects.maxSmallObjectSize() << '\n';
    std::cout << "class_for_48: " << smallObjects.classSizeFor(48) << '\n';
    smallObjects.deallocate(bytes);

    return 0;
}
