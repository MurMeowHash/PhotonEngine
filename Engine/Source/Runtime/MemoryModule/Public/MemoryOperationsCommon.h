#pragma once

#include <cstdlib>
#include <cstdint>
#include <cstddef>

struct AlignedAllocation {
    void* m_rawAddress = nullptr;
    void* m_alignedAddress = nullptr;
    uint32_t m_padding{};

    [[nodiscard]] bool IsValid() const {
        return m_rawAddress != nullptr;
    }

    void Invalidate() {
        m_rawAddress = nullptr;
        m_alignedAddress = nullptr;
        m_padding = 0;
    }
};

namespace Photon::MemoryOperationsCommon {
    template<typename T>
    T AlignForward(T ptr, T alignment) {
        return (ptr + (alignment - 1)) & ~(alignment - 1);
    }

    [[nodiscard]] inline AlignedAllocation AllocateAligned(size_t size, size_t alignment) {
        const size_t padding = alignment > alignof(std::max_align_t) ? alignment - 1 : 0;
        void* rawAddress = std::malloc(size + padding);
        if (rawAddress == nullptr)
            return {};

        AlignedAllocation allocation{};
        allocation.m_rawAddress = rawAddress;
        uintptr_t alignedAddress = AlignForward(reinterpret_cast<uintptr_t>(rawAddress), alignment);
        allocation.m_alignedAddress = static_cast<std::byte*>(rawAddress) + (alignedAddress - reinterpret_cast<uintptr_t>(rawAddress));
        return allocation;
    }

    inline void FreeAligned(AlignedAllocation& allocation) {
        if (!allocation.IsValid())
            return;

        std::free(allocation.m_rawAddress);
        allocation.Invalidate();
    }
}