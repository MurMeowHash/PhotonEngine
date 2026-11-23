#include "../Public/LinearAllocator.h"

LinearAllocator::LinearAllocator()
: LinearAllocator(LinearAllocatorCreateInfo{}) { }

LinearAllocator::LinearAllocator(const LinearAllocatorCreateInfo& createInfo)
: m_pooledChunks({createInfo.m_chunkSize}),
m_dedicatedThreshold(createInfo.m_dedicatedThreshold) { }

HostMemoryAllocation LinearAllocator::Allocate(size_t size, size_t alignment) {
    HostMemoryAllocation allocation{};
    allocation.m_isDedicated = size > m_dedicatedThreshold;

    const MemoryAllocationRequest<size_t> request{size, alignment};
    if (allocation.m_isDedicated)
        allocation.m_memory = m_dedicatedChunks.Allocate(request);
    else
        allocation.m_memory = m_pooledChunks.Allocate(request);

    return allocation;
}

void LinearAllocator::Reset() {
    m_pooledChunks.Invalidate();
    m_dedicatedChunks.Release();
}

void LinearAllocator::FreeAll() {
    m_pooledChunks.FreeAll();
    m_dedicatedChunks.Release();
}
