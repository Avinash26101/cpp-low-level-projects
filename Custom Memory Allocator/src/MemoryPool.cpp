#include "MemoryPool.h"

#include "AllocatorUtils.h"

#include <algorithm>
#include <stdexcept>

MemoryPool::MemoryPool(std::size_t blockSize, std::size_t blocksPerPage)
    : blockSize_(mem::alignUp(std::max(blockSize, sizeof(FreeNode)), mem::defaultAlignment)),
      blocksPerPage_(blocksPerPage),
      freeList_(nullptr),
      capacity_(0),
      usedBlocks_(0) {
    if (blocksPerPage_ == 0) {
        throw std::invalid_argument("blocksPerPage must be greater than zero");
    }
}

void* MemoryPool::allocate() {
    if (freeList_ == nullptr) {
        addPage();
    }

    FreeNode* node = freeList_;
    freeList_ = freeList_->next;
    ++usedBlocks_;
    return node;
}

void MemoryPool::deallocate(void* pointer) {
    if (pointer == nullptr) {
        return;
    }
    if (!owns(pointer)) {
        throw std::invalid_argument("pointer does not belong to memory pool");
    }

    auto* node = static_cast<FreeNode*>(pointer);
    node->next = freeList_;
    freeList_ = node;
    --usedBlocks_;
}

void MemoryPool::deallocateUnchecked(void* pointer) {
    if (pointer == nullptr) {
        return;
    }

    auto* node = static_cast<FreeNode*>(pointer);
    node->next = freeList_;
    freeList_ = node;
    --usedBlocks_;
}

bool MemoryPool::owns(const void* pointer) const {
    const auto* bytePointer = static_cast<const std::uint8_t*>(pointer);
    for (const Page& page : pages_) {
        if (bytePointer >= page.begin && bytePointer < page.end) {
            const std::size_t offset = static_cast<std::size_t>(bytePointer - page.begin);
            return offset % blockSize_ == 0;
        }
    }
    return false;
}

std::size_t MemoryPool::blockSize() const {
    return blockSize_;
}

std::size_t MemoryPool::capacity() const {
    return capacity_;
}

std::size_t MemoryPool::usedBlocks() const {
    return usedBlocks_;
}

std::size_t MemoryPool::freeBlocks() const {
    return capacity_ - usedBlocks_;
}

void MemoryPool::addPage() {
    auto memory = std::make_unique<std::uint8_t[]>(blockSize_ * blocksPerPage_);
    std::uint8_t* begin = memory.get();
    std::uint8_t* end = begin + blockSize_ * blocksPerPage_;

    for (std::size_t i = 0; i < blocksPerPage_; ++i) {
        auto* node = reinterpret_cast<FreeNode*>(begin + i * blockSize_);
        node->next = freeList_;
        freeList_ = node;
    }

    pages_.push_back(Page{std::move(memory), begin, end});
    capacity_ += blocksPerPage_;
}
