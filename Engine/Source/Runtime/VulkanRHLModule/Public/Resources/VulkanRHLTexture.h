#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Resources/VulkanImageViewCache.h"
#include "VulkanRHLResourceDefinitions.h"
#include "VulkanRHLFormat.h"
#include "Memory/IVulkanDeviceMemoryProvider.h"
#include <glm/glm.hpp>
#include <numeric>
#include "VulkanRHLTextureWrite.h"
#include "VulkanRHLResource.h"

class VulkanDevice;
class VulkanRHLCommandWorkContext;
class VulkanCommandBuffer;

namespace VulkanRHL {
    [[nodiscard]] inline uint32_t GetMipDimensionSize(uint32_t originalDimSize, uint32_t mip) {
        return std::max(1u, originalDimSize >> mip);
    }

    [[nodiscard]] inline uint64_t CalcTextureMipSize(const glm::u32vec3& textureExtent, uint32_t mip, uint32_t blockSize) {
        assert(blockSize != 0u);
        const uint64_t mipWidth = GetMipDimensionSize(textureExtent.x, mip);
        const uint64_t mipHeight = GetMipDimensionSize(textureExtent.y, mip);
        const uint64_t mipDepth = GetMipDimensionSize(textureExtent.z, mip);

        return mipWidth * mipHeight * mipDepth * blockSize;
    }
}

struct VulkanExternalImageCreateInfo {
    VulkanDevice* m_vulkanDevice;
    vk::Image m_imageHandle;
    VulkanRHLFormat m_format;
    VulkanRHLTextureType m_type;
    VulkanRHLTextureUsage m_usage;
    glm::u32vec3 m_extent;
    uint32_t m_mipCount;
    uint32_t m_layersCount;
    VulkanRHLPipelineUsage m_initialPipelineUsage;
};

struct RHLTextureCreateInfo {
    VulkanRHLTextureType m_type;
    VulkanRHLFormat m_format;
    VulkanRHLTextureUsage m_usage;
    glm::u32vec3 m_extent;
    uint32_t m_mipCount;
    uint32_t m_layersCount;
    VulkanRHLPipelineUsage m_initialPipelineUsage;
};

struct VulkanRHLTextureCreateInfo {
    VulkanDevice* m_vulkanDevice;
    RHLTextureCreateInfo m_rhlInfo;
};

class VulkanRHLTexture : public VulkanRHLViewableResource {
public:
    void TrackUniformPipelineUsage(VulkanRHLPipelineUsage uniformPipelineUsage) final override;

public:
    ~VulkanRHLTexture() override;
    [[nodiscard]] static VulkanRHLTexture* Create(const VulkanExternalImageCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] static VulkanRHLTexture* Create(const VulkanRHLTextureCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] vk::Image GetHandle() const;
    [[nodiscard]] VulkanImageView* GetDefaultImageView() const;
    [[nodiscard]] VulkanRHLFormat GetFormat() const;
    [[nodiscard]] glm::u32vec3 GetExtent() const;

    VulkanRHLTextureWrite BeginWrite(VulkanRHLCommandWorkContext* workContext, const VulkanRHLTextureWriteInfo& writeInfo);
    void EndWrite(VulkanRHLCommandWorkContext* workContext, const VulkanRHLTextureWriteInfo& writeInfo);
private:
    VulkanDevice* m_vulkanDevice = nullptr;

    vk::Image m_handle = nullptr;
    bool m_isExternal{};
    VulkanRHLFormat m_format{};
    VulkanRHLTextureType m_type{};
    VulkanResourceTilingType m_tilingType{};
    glm::u32vec3 m_extent;
    uint32_t m_mipCount{};
    uint32_t m_layersCount{};
    VulkanRHLPipelineUsage m_initialPipelineUsage{};

    VulkanDeviceMemoryAllocation m_activeAllocation{};
    VulkanImageViewCache* m_imageViewCache = nullptr;
    VulkanImageView* m_defaultImageView = nullptr;
    VulkanRHLFormatInfo m_formatInfo{};

    VulkanRHLTexturePendingWrite m_pendingWrite{};

    void CreateImageViewCache();
    void PoolDefaultImageView(vk::Format vulkanFormat);
    [[nodiscard]] vk::ImageViewType GetDefaultImageViewType() const;

    [[nodiscard]] bool AllocateImageMemory();

    [[nodiscard]] uint64_t GetMipAlignment() const {
        return std::lcm(4, m_formatInfo.m_blockSize);
    }

    [[nodiscard]] bool CheckMipWriteInBounds(uint32_t baseMip, uint32_t mipCount) const;
    [[nodiscard]] bool CheckLayerWriteInBounds(uint32_t baseLayer, uint32_t layersCount) const;
};