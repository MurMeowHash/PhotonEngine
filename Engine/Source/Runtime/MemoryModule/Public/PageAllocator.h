#pragma once

#include <cstddef>
#include "HostMemory.h"

struct PageAllocatorCreateInfo {
    size_t m_pageSize;
    size_t m_dedicatedThreshold;
    bool m_releaseEmptyPages;
};

class PageAllocator {
public:
    PageAllocator();
    explicit PageAllocator(const PageAllocatorCreateInfo& createInfo);

    [[nodiscard]] HostMemoryAllocation Allocate(size_t size, size_t alignment);
    void Free(HostMemoryAllocation& allocation);
    void FreeAll();
private:
    HostPagesAllocator m_pooledPages;
    HostPagesAllocatorSeparate m_dedicatedPages;
    size_t m_dedicatedThreshold;
};
