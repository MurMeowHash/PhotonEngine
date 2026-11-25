#include "../Public/Allocator.h"
#include "MemoryOperationsCommon.h"

SystemAllocator::~SystemAllocator() {
    FreeAllMemory();
}

HostMemoryAllocation SystemAllocator::AllocateMemory(size_t size, size_t alignment) {
    AlignedAllocation allocation = Photon::MemoryOperationsCommon::AllocateAligned(size, alignment);
    if (!allocation.IsValid())
        return {};

    std::byte* rawByteAddress = static_cast<std::byte*>(allocation.m_rawAddress);
    std::byte* alignedByteAddress = static_cast<std::byte*>(allocation.m_alignedAddress);
    const uintptr_t rawAddressInt = reinterpret_cast<uintptr_t>(rawByteAddress);
    const uintptr_t alignedAddressInt = reinterpret_cast<uintptr_t>(alignedByteAddress);

    HostMemoryInitializeInfo memInitializeInfo{
        rawByteAddress,
        rawAddressInt,
        {size, alignedAddressInt, alignedAddressInt - rawAddressInt}};

    m_liveAllocations.emplace(rawByteAddress);
    return HostMemoryAllocation(HostMemory(memInitializeInfo), true);
}

void SystemAllocator::FreeMemory(HostMemoryAllocation &allocation) {
    if (!allocation.IsValid())
        return;

    std::byte* rawMemory = allocation.m_memory.GetBaseHandle();
    m_liveAllocations.erase(rawMemory);
    std::free(rawMemory);
    allocation.Invalidate();
}

void SystemAllocator::FreeAllMemory() {
    for (std::byte* liveAllocation : m_liveAllocations) {
        std::free(liveAllocation);
    }

    m_liveAllocations.clear();
}

LinearAllocator::LinearAllocator(const LinearAllocatorCreateInfo& createInfo)
: m_pooledChunks({createInfo.m_chunkSize}),
m_dedicatedThreshold(createInfo.m_dedicatedThreshold) { }

HostMemoryAllocation LinearAllocator::AllocateMemory(size_t size, size_t alignment) {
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

void LinearAllocator::FreeAllMemory() {
    m_pooledChunks.FreeAll();
    m_dedicatedChunks.Release();
}

PageAllocator::PageAllocator(const PageAllocatorCreateInfo& createInfo)
: m_pooledPages({createInfo.m_pageSize, createInfo.m_releaseEmptyPages}),
m_dedicatedThreshold(createInfo.m_dedicatedThreshold) { }

HostMemoryAllocation PageAllocator::AllocateMemory(size_t size, size_t alignment) {
    HostMemoryAllocation allocation{};
    allocation.m_isDedicated = size > m_dedicatedThreshold;

    if (allocation.m_isDedicated)
        allocation.m_memory = m_dedicatedPages.Allocate(size, alignment);
    else
        allocation.m_memory = m_pooledPages.Allocate(size, alignment);

    return allocation;
}

void PageAllocator::FreeMemory(HostMemoryAllocation& allocation) {
    if (!allocation.IsValid())
        return;

    if (allocation.m_isDedicated)
        m_dedicatedPages.Free(allocation.m_memory);
    else
        m_pooledPages.Free(allocation.m_memory);

    allocation.Invalidate();
}

void PageAllocator::FreeAllMemory() {
    m_pooledPages.FreeAll();
    m_dedicatedPages.FreeAll();
}
