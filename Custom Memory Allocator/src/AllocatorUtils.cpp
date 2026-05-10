#include "AllocatorUtils.h"

#include <stdexcept>

namespace mem {

bool isPowerOfTwo(std::size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

std::size_t alignUp(std::size_t value, std::size_t alignment) {
    if (!isPowerOfTwo(alignment)) {
        throw std::invalid_argument("alignment must be a non-zero power of two");
    }
    return (value + alignment - 1) & ~(alignment - 1);
}

std::uintptr_t alignAddress(std::uintptr_t value, std::size_t alignment) {
    if (!isPowerOfTwo(alignment)) {
        throw std::invalid_argument("alignment must be a non-zero power of two");
    }
    return (value + alignment - 1) & ~(static_cast<std::uintptr_t>(alignment) - 1);
}

std::size_t paddingFor(std::uintptr_t address, std::size_t alignment) {
    return static_cast<std::size_t>(alignAddress(address, alignment) - address);
}

} // namespace mem
