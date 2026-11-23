#include "../Public/PageAllocator.h"

PageAllocator::PageAllocator()
: PageAllocator(PageAllocatorCreateInfo{}) { }

PageAllocator::PageAllocator(const PageAllocatorCreateInfo& createInfo)
: m_pooledPages({createInfo.m_pageSize, createInfo.m_releaseEmptyPages}),
m_dedicatedThreshold(createInfo.m_dedicatedThreshold) { }

HostMemoryAllocation PageAllocator::Allocate(size_t size, size_t alignment) {
    HostMemoryAllocation allocation{};
    allocation.m_isDedicated = size > m_dedicatedThreshold;

    if (allocation.m_isDedicated)
        allocation.m_memory = m_dedicatedPages.Allocate(size, alignment);
    else
        allocation.m_memory = m_pooledPages.Allocate(size, alignment);

    return allocation;
}

void PageAllocator::Free(HostMemoryAllocation& allocation) {
    if (!allocation.IsValid())
        return;

    if (allocation.m_isDedicated)
        m_dedicatedPages.Free(allocation.m_memory);
    else
        m_pooledPages.Free(allocation.m_memory);

    allocation.Invalidate();
}

void PageAllocator::FreeAll() {
    m_pooledPages.FreeAll();
    m_dedicatedPages.FreeAll();
}
