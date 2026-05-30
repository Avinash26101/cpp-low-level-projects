#include "FreeListAllocator.h"
#include "SmallObjectAllocator.h"
#include "SlabAllocator.h"

#include <chrono>
#include <iostream>
#include <random>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

template <typename Fn>
double secondsFor(Fn&& fn) {
    const auto start = Clock::now();
    fn();
    const auto end = Clock::now();
    return std::chrono::duration<double>(end - start).count();
}
}

int main() {
    constexpr std::size_t operations = 2000000;
    constexpr std::size_t liveSet = 16384;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> sizeDist(8, 128);
    std::vector<std::size_t> sizes(operations);
    for (std::size_t i = 0; i < operations; ++i) {
        sizes[i] = static_cast<std::size_t>(sizeDist(rng));
    }

    const double standardTime = secondsFor([&] {
        std::vector<char*> pointers(liveSet, nullptr);
        for (std::size_t i = 0; i < operations; ++i) {
            const std::size_t slot = i % liveSet;
            delete[] pointers[slot];
            pointers[slot] = new char[sizes[i]];
            pointers[slot][0] = 1;
        }
        for (char* pointer : pointers) {
            delete[] pointer;
        }
    });

    const double freeListTime = secondsFor([&] {
        FreeListAllocator allocator(256 * 1024 * 1024);
        std::vector<void*> pointers(liveSet, nullptr);
        for (std::size_t i = 0; i < operations; ++i) {
            const std::size_t slot = i % liveSet;
            allocator.deallocate(pointers[slot]);
            pointers[slot] = allocator.allocate(sizes[i]);
            if (pointers[slot] != nullptr) {
                static_cast<char*>(pointers[slot])[0] = 1;
            }
        }
        for (void* pointer : pointers) {
            allocator.deallocate(pointer);
        }
    });

    const double smallObjectTime = secondsFor([&] {
        SmallObjectAllocator allocator(4096);
        std::vector<void*> pointers(liveSet, nullptr);
        for (std::size_t i = 0; i < operations; ++i) {
            const std::size_t slot = i % liveSet;
            allocator.deallocate(pointers[slot]);
            pointers[slot] = allocator.allocate(sizes[i]);
            static_cast<char*>(pointers[slot])[0] = 1;
        }
        for (void* pointer : pointers) {
            allocator.deallocate(pointer);
        }
    });

    const double slabTime = secondsFor([&] {
        SlabAllocator allocator(1024);
        std::vector<void*> pointers(liveSet, nullptr);
        for (std::size_t i = 0; i < operations; ++i) {
            const std::size_t slot = i % liveSet;
            allocator.deallocate(pointers[slot]);
            pointers[slot] = allocator.allocate(sizes[i]);
            static_cast<char*>(pointers[slot])[0] = 1;
        }
        for (void* pointer : pointers) {
            allocator.deallocate(pointer);
        }
    });

    std::cout << "operations: " << operations << '\n';
    std::cout << "live_set: " << liveSet << '\n';
    std::cout << "new_delete_seconds: " << standardTime << '\n';
    std::cout << "free_list_seconds: " << freeListTime << '\n';
    std::cout << "small_object_seconds: " << smallObjectTime << '\n';
    std::cout << "slab_seconds: " << slabTime << '\n';
    std::cout << "small_object_speedup_vs_new_delete: " << (standardTime / smallObjectTime) << '\n';
    std::cout << "small_object_overhead_reduction_percent: "
              << ((standardTime - smallObjectTime) / standardTime * 100.0) << '\n';

    return 0;
}
