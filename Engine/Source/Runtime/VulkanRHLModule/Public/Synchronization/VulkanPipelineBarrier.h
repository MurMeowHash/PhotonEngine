#pragma once

#include "Resources/VulkanRHLResourceDefinitions.h"
#include "VulkanDefinitions.h"
#include <cstdint>

class VulkanRHLTexture;
class VulkanBuffer;

struct VulkanTransitionInfo {
    std::vector<vk::ImageMemoryBarrier2> m_imageMemoryBarriers;
    std::vector<vk::BufferMemoryBarrier2> m_bufferMemoryBarriers;
};

enum class VulkanPipelineImageBarrierFlags : uint32_t {
    None = 0,
    DiscardContent = 1u << 0,
};

class VulkanPipelineBarrier {
public:
    void TransitionImage(VulkanRHLTexture* vulkanImage, const VulkanTransitionScope& srcScope,
        const VulkanTransitionScope& dstScope, const vk::ImageSubresourceRange* subresourceRange = nullptr,
        VulkanPipelineImageBarrierFlags flags = VulkanPipelineImageBarrierFlags::None);
    void TransitionImage(VulkanRHLTexture* vulkanImage, VulkanRHLPipelineUsage srcUsage, vk::ImageLayout dstLayout,
        const vk::ImageSubresourceRange* subresourceRange = nullptr,
        VulkanPipelineImageBarrierFlags flags = VulkanPipelineImageBarrierFlags::None);
    void TransitionImage(VulkanRHLTexture* vulkanImage, vk::ImageLayout srcLayout, VulkanRHLPipelineUsage dstUsage,
        const vk::ImageSubresourceRange* subresourceRange = nullptr,
        VulkanPipelineImageBarrierFlags flags = VulkanPipelineImageBarrierFlags::None);
    void TransitionBuffer(VulkanBuffer* vulkanBuffer, const VulkanTransitionScope& srcScope,
        const VulkanTransitionScope& dstScope, vk::DeviceSize offset, vk::DeviceSize size);
    void TransitionBuffer(VulkanBuffer* vulkanBuffer, const VulkanTransitionScope& srcScope,
        VulkanRHLBufferUsage dstUsage, vk::DeviceSize offset, vk::DeviceSize size);

    [[nodiscard]] VulkanTransitionInfo PackTransitionInfo();
    void Reset();
private:
    std::vector<vk::ImageMemoryBarrier2> m_imageMemoryBarriers;
    std::vector<vk::BufferMemoryBarrier2> m_bufferMemoryBarriers;
};