#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class MemoryPool {
public:
    MemoryPool(std::size_t blockSize, std::size_t blocksPerPage = 1024);
    ~MemoryPool() = default;

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

    void* allocate();
    void deallocate(void* pointer);
    void deallocateUnchecked(void* pointer);
    bool owns(const void* pointer) const;

    std::size_t blockSize() const;
    std::size_t capacity() const;
    std::size_t usedBlocks() const;
    std::size_t freeBlocks() const;

private:
    struct FreeNode {
        FreeNode* next;
    };

    struct Page {
        std::unique_ptr<std::uint8_t[]> memory;
        std::uint8_t* begin;
        std::uint8_t* end;
    };

    void addPage();

    std::size_t blockSize_;
    std::size_t blocksPerPage_;
    std::vector<Page> pages_;
    FreeNode* freeList_;
    std::size_t capacity_;
    std::size_t usedBlocks_;
};
