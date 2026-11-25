#pragma once

#include <concepts>
#include <cstddef>
#include "FactoryGlobals.h"
#include "HostMemory.h"
#include "Configurations/MemoryAllocationConfiguration.h"
#include <unordered_set>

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

struct SystemAllocatorCreateInfo {

};

class SystemAllocator {
public:
    ~SystemAllocator();
    explicit SystemAllocator(MOCK_CREATE_INFO const SystemAllocatorCreateInfo& createInfo) {}

    HostMemoryAllocation AllocateMemory(size_t size, size_t alignment);
    void FreeMemory(HostMemoryAllocation& allocation);
    void FreeAllMemory();

private:
    std::unordered_set<std::byte*> m_liveAllocations;
};

struct LinearAllocatorCreateInfo {
    size_t m_chunkSize;
    size_t m_dedicatedThreshold;

    static constexpr LinearAllocatorCreateInfo Values(size_t chunkSize, size_t dedicatedThreshold) {
        return LinearAllocatorCreateInfo(chunkSize, dedicatedThreshold);
    }

    static constexpr LinearAllocatorCreateInfo Default() {
        return LinearAllocatorCreateInfo(
            MemoryAllocationConfiguration::k_defaultMemoryChunkSize,
            MemoryAllocationConfiguration::k_defaultMemoryChunkSize / MemoryAllocationConfiguration::k_defaultMaxSharedAllocationPart
            );
    }

    static constexpr LinearAllocatorCreateInfo WithChunkSize(size_t chunkSize) {
        return LinearAllocatorCreateInfo(chunkSize, chunkSize / MemoryAllocationConfiguration::k_defaultMaxSharedAllocationPart);
    }

    static constexpr LinearAllocatorCreateInfo DedicateOnlyOversized(size_t chunkSize) {
        return LinearAllocatorCreateInfo(chunkSize, chunkSize);
    }
};

class LinearAllocator {
public:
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

    static constexpr PageAllocatorCreateInfo Values(size_t pageSize, size_t dedicatedThreshold) {
        return PageAllocatorCreateInfo{pageSize, dedicatedThreshold, MemoryAllocationConfiguration::k_defaultReleaseEmptyPages};
    }

    static constexpr PageAllocatorCreateInfo WithPageSize(size_t pageSize) {
        return PageAllocatorCreateInfo{
            pageSize,
            pageSize / MemoryAllocationConfiguration::k_defaultMaxSharedAllocationPart,
            MemoryAllocationConfiguration::k_defaultReleaseEmptyPages
        };
    }

    static constexpr PageAllocatorCreateInfo DedicateOnlyOversized(size_t pageSize) {
        return PageAllocatorCreateInfo{
            pageSize,
            pageSize,
            MemoryAllocationConfiguration::k_defaultReleaseEmptyPages
        };
    }

    [[nodiscard]] constexpr PageAllocatorCreateInfo KeepEmptyPages() const {
        PageAllocatorCreateInfo createInfo = *this;
        createInfo.m_releaseEmptyPages = false;
        return createInfo;
    }

    [[nodiscard]] constexpr PageAllocatorCreateInfo DiscardEmptyPages() const {
        PageAllocatorCreateInfo createInfo = *this;
        createInfo.m_releaseEmptyPages = true;
        return createInfo;
    }
};

class PageAllocator {
public:
    explicit PageAllocator(const PageAllocatorCreateInfo& createInfo);

    [[nodiscard]] HostMemoryAllocation AllocateMemory(size_t size, size_t alignment);
    void FreeMemory(HostMemoryAllocation& allocation);
    void FreeAllMemory();
private:
    HostPagesAllocator m_pooledPages;
    HostPagesAllocatorSeparate m_dedicatedPages;
    size_t m_dedicatedThreshold;
};
