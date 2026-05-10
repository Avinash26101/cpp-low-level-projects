# Custom Memory Allocator

A C++17 low-level systems project for interview practice. It implements allocator building blocks commonly discussed in Google-level C++ interviews:

- `malloc` / `free` style heap allocation
- Free-list allocator with block splitting and coalescing
- Fixed-size memory pool
- Slab allocator for cache-friendly object allocation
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
  SlabAllocator.h
src/
  AllocatorUtils.cpp
  FreeListAllocator.cpp
  MemoryPool.cpp
  SlabAllocator.cpp
  main.cpp
benchmark/
  Benchmark.cpp
```

## Key Ideas

The free-list allocator owns one contiguous heap region. Each block has a header and footer containing size and allocation state. `allocate()` finds a free block, aligns the payload, splits large blocks, and returns the user pointer. `deallocate()` marks the block free and coalesces neighboring free blocks to reduce external fragmentation.

The memory pool allocates fixed-size blocks from pages. It is fast because every allocation is just a pop from a singly linked free list.

The slab allocator groups pools by size class, improving cache locality and reducing fragmentation for common small allocations.
