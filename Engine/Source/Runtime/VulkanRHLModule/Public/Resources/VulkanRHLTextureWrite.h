#pragma once

#include <cstdint>
#include "Configurations/VulkanLimitsConfiguration.h"
#include "VulkanStagingBufferAllocator.h"

class VulkanBuffer;

struct VulkanRHLTextureWriteInfo {
    uint32_t m_baseMip;
    uint32_t m_mipsCount;
    uint32_t m_baseLayer;
    uint32_t m_layersCount;
};

struct VulkanRHLTextureWriteRange {
    void* m_writeDest;
    uint64_t m_writeSize;
    uint32_t m_blockStride;
    uint64_t m_rowStride;
    uint64_t m_sliceStride;
    uint64_t m_layerStride;
    glm::u32vec3 m_mipExtent;
};

struct VulkanRHLTextureWrite {
    std::array<VulkanRHLTextureWriteRange, Photon::Vulkan::LimitsConfiguration::g_maxMipMaps> m_mipWriteResults;
    uint32_t m_mipsCount;
};

struct VulkanRHLPendingMipWriteData {
    uint64_t m_mipOffset;
    glm::u32vec3 m_mipExtent;
};

struct VulkanRHLTexturePendingWrite {
    VulkanStagingBufferAllocation m_stagingBufferAllocation;
    std::array<VulkanRHLPendingMipWriteData, Photon::Vulkan::LimitsConfiguration::g_maxMipMaps> m_pendingMipWriteData{};

    [[nodiscard]] bool IsValid() const {
        return m_stagingBufferAllocation.IsValid();
    }

    void Invalidate() {
        m_stagingBufferAllocation.Invalidate();
    }
};

template<typename TTexel>
struct VulkanRHLTextureWriteAccessRowView {
    TTexel* m_writeDest;
    uint64_t m_blockStride;

    TTexel* operator[](uint64_t x) {
        return m_writeDest + x * m_blockStride;
    }
};

template<typename TTexel>
struct VulkanRHLTextureWriteAccessSliceView {
    TTexel* m_writeDest;
    uint64_t m_blockStride;
    uint64_t m_rowStride;

    VulkanRHLTextureWriteAccessRowView<TTexel> operator[](uint64_t y) {
        return VulkanRHLTextureWriteAccessRowView<TTexel>(m_writeDest + y * m_rowStride, m_blockStride);
    }
};

template<typename TTexel>
struct VulkanRHLTextureWriteAccessMipView {
    TTexel* m_writeDest;
    uint64_t m_blockStride;
    uint64_t m_rowStride;
    uint64_t m_sliceStride;

    VulkanRHLTextureWriteAccessSliceView<TTexel> operator[](uint64_t z) {
        return VulkanRHLTextureWriteAccessSliceView<TTexel>(m_writeDest + z * m_sliceStride, m_blockStride, m_rowStride);
    }
};

template<typename TTexel>
struct VulkanRHLTextureWriteAccessView {
    TTexel* m_writeDest;
    uint64_t m_blockStride;
    uint64_t m_rowStride;
    uint32_t m_sliceStride;
    uint64_t m_layerStride;

    explicit VulkanRHLTextureWriteAccessView(const VulkanRHLTextureWriteRange& writeRange)
    : m_writeDest(static_cast<TTexel*>(writeRange.m_writeDest)), m_blockStride(writeRange.m_blockStride),
    m_rowStride(writeRange.m_rowStride), m_sliceStride(writeRange.m_sliceStride), m_layerStride(writeRange.m_layerStride) { }

    VulkanRHLTextureWriteAccessMipView<TTexel> operator[](uint64_t layer) {
        return VulkanRHLTextureWriteAccessMipView<TTexel>{m_writeDest + layer * m_layerStride, m_blockStride, m_rowStride, m_sliceStride};
    }
};