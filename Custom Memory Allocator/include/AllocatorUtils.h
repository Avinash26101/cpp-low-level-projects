#pragma once

#include <cstddef>
#include <cstdint>

namespace mem {

constexpr std::size_t defaultAlignment = alignof(std::max_align_t);

bool isPowerOfTwo(std::size_t value);
std::size_t alignUp(std::size_t value, std::size_t alignment);
std::uintptr_t alignAddress(std::uintptr_t value, std::size_t alignment);
std::size_t paddingFor(std::uintptr_t address, std::size_t alignment);

} // namespace mem
