#pragma once

#include <concepts>
#include <cstddef>
#include "FactoryGlobals.h"
#include "HostMemory.h"
#include "Configurations/MemoryAllocationConfiguration.h"

template<typename TAllocator>
concept RawAllocator = requires(TAllocator& allocator, size_t size, size_t alignment) {
    { allocator.AllocateMemory(size, alignment) } -> std::same_as<HostMemoryAllocation>;
}
&& requires(TAllocator& allocator) {
    { allocator.FreeAllMemory() } -> std::same_as<void>;
};

template<typename TAllocator>
concept ResettableAllocator = RawAllocator<TAllocator> && requires(TAllocator& allocator) {
    allocator.Reset();
};

template<typename TAllocator>
concept IndividualFreeingAllocator = RawAllocator<TAllocator> && requires(TAllocator& allocator, HostMemoryAllocation& allocation) {
    allocator.FreeMemory(allocation);
};

namespace MemoryModule {
    template<RawAllocator TAllocator, typename TElement>
    HostMemoryAllocation AllocateMemory(TAllocator& allocator, size_t elementsCount) {
        return allocator.AllocateMemory(elementsCount * sizeof(TElement), alignof(TElement));
    }
}

struct DefaultAllocatorCreateInfo {

};

class DefaultAllocator {
public:
    explicit DefaultAllocator(MOCK_CREATE_INFO const DefaultAllocatorCreateInfo& createInfo) {}

    HostMemoryAllocation AllocateMemory(size_t size, size_t alignment) {
        return HostMemoryAllocation(m_dedicatedAllocator.Allocate({size, alignment}), true);
    }

    void FreeAllMemory() {
        m_dedicatedAllocator.FreeAll();
    }

private:
    HostChunksAllocatorSeparate m_dedicatedAllocator{};
};

struct LinearAllocatorCreateInfo {
    size_t m_chunkSize;
    size_t m_dedicatedThreshold;

    static LinearAllocatorCreateInfo FromValues(size_t chunkSize, size_t dedicatedThreshold) {
        return LinearAllocatorCreateInfo(chunkSize, dedicatedThreshold);
    }

    static LinearAllocatorCreateInfo FromDefaults() {
        return LinearAllocatorCreateInfo(
            MemoryAllocationConfiguration::k_defaultMemoryChunkSize,
            MemoryAllocationConfiguration::k_defaultMemoryChunkSize / MemoryAllocationConfiguration::k_defaultMaxSharedAllocationPart
            );
    }

    static LinearAllocatorCreateInfo FromSizeDefaultDedicated(size_t chunkSize) {
        return LinearAllocatorCreateInfo(chunkSize, chunkSize / MemoryAllocationConfiguration::k_defaultMaxSharedAllocationPart);
    }

    static LinearAllocatorCreateInfo FromEmptyThreshold(size_t chunkSize) {
        return LinearAllocatorCreateInfo(chunkSize, chunkSize);
    }
};

class LinearAllocator {
public:
    LinearAllocator();
    explicit LinearAllocator(const LinearAllocatorCreateInfo& createInfo);

    [[nodiscard]] HostMemoryAllocation AllocateMemory(size_t size, size_t alignment);
    void Reset();
    void FreeAllMemory();

private:
    HostChunksAllocator m_pooledChunks;
    HostChunksAllocatorSeparate m_dedicatedChunks;
    size_t m_dedicatedThreshold;
};

struct PageAllocatorCreateInfo {
    size_t m_pageSize;
    size_t m_dedicatedThreshold;
    bool m_releaseEmptyPages;
};

class PageAllocator {
public:
    PageAllocator();
    explicit PageAllocator(const PageAllocatorCreateInfo& createInfo);

    [[nodiscard]] HostMemoryAllocation AllocateMemory(size_t size, size_t alignment);
    void FreeMemory(HostMemoryAllocation& allocation);
    void FreeAllMemory();
private:
    HostPagesAllocator m_pooledPages;
    HostPagesAllocatorSeparate m_dedicatedPages;
    size_t m_dedicatedThreshold;
};
