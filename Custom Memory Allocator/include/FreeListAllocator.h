#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

class FreeListAllocator {
public:
    struct Stats {
        std::size_t heapSize;
        std::size_t usedBytes;
        std::size_t freeBytes;
        std::size_t allocationCount;
        std::size_t freeBlockCount;
        std::size_t largestFreeBlock;
        double externalFragmentation;
    };

    explicit FreeListAllocator(std::size_t heapSize);
    ~FreeListAllocator();

    FreeListAllocator(const FreeListAllocator&) = delete;
    FreeListAllocator& operator=(const FreeListAllocator&) = delete;

    void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t));
    void deallocate(void* pointer);
    bool owns(const void* pointer) const;
    Stats stats() const;
    void reset();

private:
    struct BlockHeader {
        std::size_t size;
        bool allocated;
        BlockHeader* prevFree;
        BlockHeader* nextFree;
    };

    struct BlockFooter {
        std::size_t size;
        bool allocated;
    };

    static constexpr std::size_t minPayloadSize = sizeof(void*);
    static constexpr std::size_t headerSize = sizeof(BlockHeader);
    static constexpr std::size_t footerSize = sizeof(BlockFooter);
    static constexpr std::size_t overheadSize = headerSize + footerSize;

    std::uint8_t* blockToPayload(BlockHeader* block) const;
    BlockHeader* payloadToBlock(void* pointer) const;
    BlockFooter* footerFor(BlockHeader* block) const;
    BlockHeader* nextPhysical(BlockHeader* block) const;
    BlockHeader* previousPhysical(BlockHeader* block) const;
    bool isInsideHeap(const void* pointer) const;

    void initializeSingleFreeBlock();
    void writeFooter(BlockHeader* block);
    void insertFree(BlockHeader* block);
    void removeFree(BlockHeader* block);
    BlockHeader* findFirstFit(std::size_t requiredBlockSize) const;
    void splitIfLargeEnough(BlockHeader* block, std::size_t requiredBlockSize);
    BlockHeader* coalesce(BlockHeader* block);

    std::unique_ptr<std::uint8_t[]> heap_;
    std::size_t heapSize_;
    BlockHeader* freeListHead_;
    std::size_t usedBytes_;
    std::size_t allocationCount_;
};
