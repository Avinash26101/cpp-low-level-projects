cmake_minimum_required(VERSION 3.16)
project(CustomMemoryAllocator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(memory_allocator_lib
    src/AllocatorUtils.cpp
    src/FreeListAllocator.cpp
    src/MemoryPool.cpp
    src/SmallObjectAllocator.cpp
    src/SlabAllocator.cpp
)

target_include_directories(memory_allocator_lib PUBLIC include)

add_executable(allocator_demo src/main.cpp)
target_link_libraries(allocator_demo PRIVATE memory_allocator_lib)

add_executable(allocator_benchmark benchmark/Benchmark.cpp)
target_link_libraries(allocator_benchmark PRIVATE memory_allocator_lib)
