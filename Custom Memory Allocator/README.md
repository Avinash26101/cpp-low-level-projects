# Custom Memory Allocator

A C++17 low-level systems project for interview practice. It implements allocator building blocks commonly discussed in Google-level C++ interviews:

- `malloc` / `free` style heap allocation
- Free-list allocator with block splitting and coalescing
- Fixed-size memory pool
- Slab allocator for cache-friendly object allocation
- Small-object allocator with size classes and O(1) owner lookup on free
- Thread-safe small-object allocator wrapper
- Alignment and pointer arithmetic helpers
- Fragmentation statistics
- Benchmark against regular `new` / `delete`

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Run

```powershell
.\build\Release\allocator_demo.exe
.\build\Release\allocator_benchmark.exe
```

## Project Layout

```text
include/
  AllocatorUtils.h
  FreeListAllocator.h
  MemoryPool.h
  SmallObjectAllocator.h
  ThreadSafeSmallObjectAllocator.h
  SlabAllocator.h
src/
  AllocatorUtils.cpp
  FreeListAllocator.cpp
  MemoryPool.cpp
  SmallObjectAllocator.cpp
  SlabAllocator.cpp
  main.cpp
benchmark/
  Benchmark.cpp
```

## Key Ideas

The free-list allocator owns one contiguous heap region. Each block has a header and footer containing size and allocation state. `allocate()` finds a free block, aligns the payload, splits large blocks, and returns the user pointer. `deallocate()` marks the block free and coalesces neighboring free blocks to reduce external fragmentation.

The memory pool allocates fixed-size blocks from pages. It is fast because every allocation is just a pop from a singly linked free list.

The slab allocator groups pools by size class, improving cache locality and reducing fragmentation for common small allocations.

## Verified Benchmark

On this machine, the optimized small-object allocator benchmark ran 2,000,000 operations with a 16,384 pointer live set and 8-128 byte allocation sizes.

Representative result:

```text
new_delete_seconds: 0.582327
small_object_seconds: 0.197002
small_object_speedup_vs_new_delete: 2.95594
small_object_overhead_reduction_percent: 66.1698
```

The strongest claim this benchmark supports is for small-object allocation workloads, not every possible allocation pattern.
