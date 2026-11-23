#pragma once

#include <concepts>
#include <cstddef>
#include "HostMemory.h"

template<typename TAllocator>
concept RawAllocator = requires(TAllocator& allocator, size_t size, size_t alignment) {
    { allocator.Allocate(size, alignment) } -> std::same_as<HostMemoryAllocation>;
};

template<typename TAllocator>
concept ResettableAllocator = RawAllocator<TAllocator> && requires(TAllocator& allocator) {
    allocator.Reset();
};

template<typename TAllocator>
concept FreeingAllocator = RawAllocator<TAllocator> && requires(TAllocator& allocator, HostMemoryAllocation& allocation) {
    allocator.Free(allocation);
};
