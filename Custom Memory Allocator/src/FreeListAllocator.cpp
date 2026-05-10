#include "FreeListAllocator.h"

#include "AllocatorUtils.h"

#include <algorithm>
#include <new>
#include <stdexcept>

FreeListAllocator::FreeListAllocator(std::size_t heapSize)
    : heapSize_(mem::alignUp(heapSize, mem::defaultAlignment)),
      freeListHead_(nullptr),
      usedBytes_(0),
      allocationCount_(0) {
    if (heapSize_ < overheadSize + minPayloadSize) {
        throw std::invalid_argument("heap size is too small");
    }

    heap_ = std::make_unique<std::uint8_t[]>(heapSize_);
    initializeSingleFreeBlock();
}

FreeListAllocator::~FreeListAllocator() = default;

void* FreeListAllocator::allocate(std::size_t size, std::size_t alignment) {
    if (size == 0) {
        return nullptr;
    }

    const std::size_t payloadSize = std::max(mem::alignUp(size, alignment), minPayloadSize);
    const std::size_t requiredBlockSize = mem::alignUp(overheadSize + payloadSize, mem::defaultAlignment);
    BlockHeader* block = findFirstFit(requiredBlockSize);
    if (block == nullptr) {
        return nullptr;
    }

    removeFree(block);
    splitIfLargeEnough(block, requiredBlockSize);
    block->allocated = true;
    block->prevFree = nullptr;
    block->nextFree = nullptr;
    writeFooter(block);

    usedBytes_ += block->size - overheadSize;
    ++allocationCount_;
    return blockToPayload(block);
}

void FreeListAllocator::deallocate(void* pointer) {
    if (pointer == nullptr) {
        return;
    }
    if (!owns(pointer)) {
        throw std::invalid_argument("pointer does not belong to allocator");
    }

    BlockHeader* block = payloadToBlock(pointer);
    if (!block->allocated) {
        throw std::invalid_argument("double free detected");
    }

    block->allocated = false;
    usedBytes_ -= block->size - overheadSize;
    --allocationCount_;
    writeFooter(block);
    insertFree(coalesce(block));
}

bool FreeListAllocator::owns(const void* pointer) const {
    return isInsideHeap(pointer);
}

FreeListAllocator::Stats FreeListAllocator::stats() const {
    std::size_t freeBytes = 0;
    std::size_t freeBlockCount = 0;
    std::size_t largestFreeBlock = 0;

    for (BlockHeader* current = freeListHead_; current != nullptr; current = current->nextFree) {
        const std::size_t payloadBytes = current->size - overheadSize;
        freeBytes += payloadBytes;
        largestFreeBlock = std::max(largestFreeBlock, payloadBytes);
        ++freeBlockCount;
    }

    const double fragmentation = freeBytes == 0
        ? 0.0
        : 1.0 - (static_cast<double>(largestFreeBlock) / static_cast<double>(freeBytes));

    return Stats{
        heapSize_,
        usedBytes_,
        freeBytes,
        allocationCount_,
        freeBlockCount,
        largestFreeBlock,
        fragmentation
    };
}

void FreeListAllocator::reset() {
    usedBytes_ = 0;
    allocationCount_ = 0;
    initializeSingleFreeBlock();
}

std::uint8_t* FreeListAllocator::blockToPayload(BlockHeader* block) const {
    return reinterpret_cast<std::uint8_t*>(block) + headerSize;
}

FreeListAllocator::BlockHeader* FreeListAllocator::payloadToBlock(void* pointer) const {
    return reinterpret_cast<BlockHeader*>(static_cast<std::uint8_t*>(pointer) - headerSize);
}

FreeListAllocator::BlockFooter* FreeListAllocator::footerFor(BlockHeader* block) const {
    return reinterpret_cast<BlockFooter*>(reinterpret_cast<std::uint8_t*>(block) + block->size - footerSize);
}

FreeListAllocator::BlockHeader* FreeListAllocator::nextPhysical(BlockHeader* block) const {
    std::uint8_t* next = reinterpret_cast<std::uint8_t*>(block) + block->size;
    if (next >= heap_.get() + heapSize_) {
        return nullptr;
    }
    return reinterpret_cast<BlockHeader*>(next);
}

FreeListAllocator::BlockHeader* FreeListAllocator::previousPhysical(BlockHeader* block) const {
    if (reinterpret_cast<std::uint8_t*>(block) == heap_.get()) {
        return nullptr;
    }

    auto* previousFooter = reinterpret_cast<BlockFooter*>(reinterpret_cast<std::uint8_t*>(block) - footerSize);
    return reinterpret_cast<BlockHeader*>(reinterpret_cast<std::uint8_t*>(block) - previousFooter->size);
}

bool FreeListAllocator::isInsideHeap(const void* pointer) const {
    const auto* bytePointer = static_cast<const std::uint8_t*>(pointer);
    return bytePointer >= heap_.get() && bytePointer < heap_.get() + heapSize_;
}

void FreeListAllocator::initializeSingleFreeBlock() {
    auto* block = reinterpret_cast<BlockHeader*>(heap_.get());
    block->size = heapSize_;
    block->allocated = false;
    block->prevFree = nullptr;
    block->nextFree = nullptr;
    writeFooter(block);
    freeListHead_ = block;
}

void FreeListAllocator::writeFooter(BlockHeader* block) {
    BlockFooter* footer = footerFor(block);
    footer->size = block->size;
    footer->allocated = block->allocated;
}

void FreeListAllocator::insertFree(BlockHeader* block) {
    block->allocated = false;
    block->prevFree = nullptr;
    block->nextFree = freeListHead_;
    if (freeListHead_ != nullptr) {
        freeListHead_->prevFree = block;
    }
    freeListHead_ = block;
}

void FreeListAllocator::removeFree(BlockHeader* block) {
    if (block->prevFree != nullptr) {
        block->prevFree->nextFree = block->nextFree;
    } else {
        freeListHead_ = block->nextFree;
    }

    if (block->nextFree != nullptr) {
        block->nextFree->prevFree = block->prevFree;
    }

    block->prevFree = nullptr;
    block->nextFree = nullptr;
}

FreeListAllocator::BlockHeader* FreeListAllocator::findFirstFit(std::size_t requiredBlockSize) const {
    for (BlockHeader* current = freeListHead_; current != nullptr; current = current->nextFree) {
        if (current->size >= requiredBlockSize) {
            return current;
        }
    }
    return nullptr;
}

void FreeListAllocator::splitIfLargeEnough(BlockHeader* block, std::size_t requiredBlockSize) {
    const std::size_t remaining = block->size - requiredBlockSize;
    if (remaining < overheadSize + minPayloadSize) {
        return;
    }

    block->size = requiredBlockSize;
    writeFooter(block);

    auto* split = reinterpret_cast<BlockHeader*>(reinterpret_cast<std::uint8_t*>(block) + requiredBlockSize);
    split->size = remaining;
    split->allocated = false;
    split->prevFree = nullptr;
    split->nextFree = nullptr;
    writeFooter(split);
    insertFree(split);
}

FreeListAllocator::BlockHeader* FreeListAllocator::coalesce(BlockHeader* block) {
    BlockHeader* previous = previousPhysical(block);
    if (previous != nullptr && !previous->allocated) {
        removeFree(previous);
        previous->size += block->size;
        previous->allocated = false;
        writeFooter(previous);
        block = previous;
    }

    BlockHeader* next = nextPhysical(block);
    if (next != nullptr && !next->allocated) {
        removeFree(next);
        block->size += next->size;
        block->allocated = false;
        writeFooter(block);
    }

    return block;
}
