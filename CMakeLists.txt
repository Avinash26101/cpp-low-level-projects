cmake_minimum_required(VERSION 3.16)
project(InMemoryKVStore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(kvstore_lib
    src/KVStore.cpp
    src/Persistence.cpp
    src/TCPServer.cpp
    src/ThreadPool.cpp
)

target_include_directories(kvstore_lib PUBLIC include)

if (WIN32)
    target_link_libraries(kvstore_lib PUBLIC ws2_32)
endif()

add_executable(kvstore_server src/main.cpp)
target_link_libraries(kvstore_server PRIVATE kvstore_lib)

add_executable(kv_benchmark benchmark/Benchmark.cpp)
target_include_directories(kv_benchmark PRIVATE include)

if (WIN32)
    target_link_libraries(kv_benchmark PRIVATE ws2_32)
endif()
