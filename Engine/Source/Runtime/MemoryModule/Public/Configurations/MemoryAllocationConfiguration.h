#pragma once

#include <cstddef>

namespace MemoryAllocationConfiguration {
    inline constexpr size_t k_defaultMemoryChunkSize = 4096;
    inline constexpr size_t k_defaultMaxSharedAllocationPart = 2;
    inline constexpr bool k_defaultReleaseEmptyPages = false;
}