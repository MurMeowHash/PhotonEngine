#pragma once

#include <cstddef>
#include "HostMemory.h"

struct LinearAllocatorCreateInfo {
    size_t m_chunkSize;
    size_t m_dedicatedThreshold;
};

class LinearAllocator {
public:
    LinearAllocator();
    explicit LinearAllocator(const LinearAllocatorCreateInfo& createInfo);

    [[nodiscard]] HostMemoryAllocation Allocate(size_t size, size_t alignment);
    void Reset();
    void FreeAll();

private:
    HostChunksAllocator m_pooledChunks;
    HostChunksAllocatorSeparate m_dedicatedChunks;
    size_t m_dedicatedThreshold;
};
