#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Resources/VulkanImageViewCache.h"
#include "VulkanResource.h"
#include "Resources/VulkanResourceTransition.h"
#include "VulkanRHLResourceDefinitions.h"
#include "VulkanRHLFormat.h"
#include "Memory/IVulkanDeviceMemoryProvider.h"

class VulkanDevice;

struct VulkanExternalImageCreateInfo {
    VulkanDevice* m_vulkanDevice;
    vk::Image m_imageHandle;
    VulkanRHLFormat m_format;
    VulkanRHLTextureType m_type;
    VulkanRHLTextureUsage m_usage;
    uint32_t m_width;
    uint32_t m_height;
    uint32_t m_depth;
};

struct RHLTextureCreateInfo {
    VulkanRHLTextureType m_type;
    VulkanRHLFormat m_format;
    VulkanRHLTextureUsage m_usage;
    uint32_t m_width;
    uint32_t m_height;
    uint32_t m_depth;
};

struct VulkanRHLTextureCreateInfo {
    VulkanDevice* m_vulkanDevice;
    RHLTextureCreateInfo m_rhlInfo;
};

class VulkanRHLTexture : public VulkanResource {
public:
    [[nodiscard]] bool IsDedicated() const override;
    void CommitPendingTransitionScope() override;

public:
    ~VulkanRHLTexture() override;
    [[nodiscard]] static VulkanRHLTexture* Create(const VulkanExternalImageCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] static VulkanRHLTexture* Create(const VulkanRHLTextureCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] vk::Image GetHandle() const;
    [[nodiscard]] VulkanImageView* GetDefaultImageView() const;
    [[nodiscard]] VulkanRHLFormat GetFormat() const;
    [[nodiscard]] uint32_t GetWidth() const;
    [[nodiscard]] uint32_t GetHeight() const;
    [[nodiscard]] uint32_t GetDepth() const;
    void TrackLastTransitionScope(const VulkanPipelineImageTransitionScope& transitionScope);
    [[nodiscard]] vk::ImageLayout GetLastLayout() const;
private:
    VulkanDevice* m_vulkanDevice = nullptr;

    vk::Image m_handle = nullptr;
    bool m_isExternal{};
    VulkanRHLFormat m_format{};
    VulkanRHLTextureType m_type{};
    VulkanResourceTilingType m_tilingType{};
    uint32_t m_width{};
    uint32_t m_height{};
    uint32_t m_depth{};

    VulkanDeviceMemoryAllocation m_activeAllocation{};
    VulkanImageViewCache* m_imageViewCache = nullptr;
    VulkanImageView* m_defaultImageView = nullptr;

    vk::ImageLayout m_lastTransitionLayout{};
    VulkanPipelineImageTransitionScope m_pendingTransitionScope{};

    void CreateImageViewCache();
    void PoolDefaultImageView(vk::Format vulkanFormat);
    [[nodiscard]] vk::ImageViewType GetDefaultImageViewType() const;

    [[nodiscard]] bool AllocateImageMemory();
};