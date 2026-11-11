#include "../../Public/Synchronization/VulkanPipelineBarrier.h"
#include "Resources/VulkanBuffer.h"
#include "Resources/VulkanRHLTexture.h"
#include "Resources/VulkanResourceUtils.h"
#include "CoreUtils.h"

void VulkanPipelineBarrier::TransitionImage(VulkanRHLTexture* vulkanImage, const VulkanTransitionScope& srcScope,
        const VulkanTransitionScope& dstScope, const vk::ImageSubresourceRange* subresourceRange, VulkanPipelineImageBarrierFlags flags) {
    vk::ImageMemoryBarrier2 imageMemoryBarrier{};
    imageMemoryBarrier.srcStageMask = srcScope.m_pipelineStage;
    imageMemoryBarrier.srcAccessMask = srcScope.m_access;
    imageMemoryBarrier.dstStageMask = dstScope.m_pipelineStage;
    imageMemoryBarrier.dstAccessMask = dstScope.m_access;
    imageMemoryBarrier.oldLayout = IS_FLAG_SET(flags, VulkanPipelineImageBarrierFlags::DiscardContent) ? vk::ImageLayout::eUndefined : srcScope.m_imageLayout;
    imageMemoryBarrier.newLayout = dstScope.m_imageLayout;
    imageMemoryBarrier.srcQueueFamilyIndex = srcScope.m_queueFamily;
    imageMemoryBarrier.dstQueueFamilyIndex = dstScope.m_queueFamily;
    imageMemoryBarrier.image = vulkanImage->GetHandle();

    if (subresourceRange != nullptr)
        imageMemoryBarrier.subresourceRange = *subresourceRange;
    else
        imageMemoryBarrier.subresourceRange = vulkanImage->GetDefaultImageView()->GetSubresourceRange();

    m_imageMemoryBarriers.emplace_back(imageMemoryBarrier);
}

void VulkanPipelineBarrier::TransitionImage(VulkanRHLTexture *vulkanImage, VulkanRHLPipelineUsage srcUsage,
    vk::ImageLayout dstLayout, const vk::ImageSubresourceRange *subresourceRange, VulkanPipelineImageBarrierFlags flags) {
    TransitionImage(
        vulkanImage,
        VulkanTransitionScope(Vulkan::TranslatePipelineUsageToTransitionScope(srcUsage, true)),
        VulkanTransitionScope(Vulkan::DeduceTransitionDataFromLayout(dstLayout)),
        subresourceRange,
        flags
        );
}

void VulkanPipelineBarrier::TransitionImage(VulkanRHLTexture *vulkanImage, vk::ImageLayout srcLayout,
    VulkanRHLPipelineUsage dstUsage, const vk::ImageSubresourceRange *subresourceRange, VulkanPipelineImageBarrierFlags flags) {
    TransitionImage(
        vulkanImage,
        VulkanTransitionScope(Vulkan::DeduceTransitionDataFromLayout(srcLayout)),
        VulkanTransitionScope(Vulkan::TranslatePipelineUsageToTransitionScope(dstUsage, false)),
        subresourceRange,
        flags
        );
}

void VulkanPipelineBarrier::TransitionBuffer(VulkanBuffer* vulkanBuffer, const VulkanTransitionScope& srcScope,
                                             const VulkanTransitionScope& dstScope, vk::DeviceSize offset, vk::DeviceSize size) {
    vk::BufferMemoryBarrier2 bufferMemoryBarrier{};
    bufferMemoryBarrier.srcStageMask = srcScope.m_pipelineStage;
    bufferMemoryBarrier.srcAccessMask = srcScope.m_access;
    bufferMemoryBarrier.dstStageMask = dstScope.m_pipelineStage;
    bufferMemoryBarrier.dstAccessMask = dstScope.m_access;
    bufferMemoryBarrier.srcQueueFamilyIndex = srcScope.m_queueFamily;
    bufferMemoryBarrier.dstQueueFamilyIndex = dstScope.m_queueFamily;
    bufferMemoryBarrier.buffer = vulkanBuffer->GetHandle();
    bufferMemoryBarrier.offset = offset;
    bufferMemoryBarrier.size = size;
    m_bufferMemoryBarriers.emplace_back(bufferMemoryBarrier);
}

void VulkanPipelineBarrier::TransitionBuffer(VulkanBuffer *vulkanBuffer, const VulkanTransitionScope &srcScope,
    VulkanRHLBufferUsage dstUsage, vk::DeviceSize offset, vk::DeviceSize size) {
    TransitionBuffer(
        vulkanBuffer,
        srcScope,
        VulkanTransitionScope(Vulkan::DeduceTransitionDataFromBufferUsage(dstUsage)),
        offset,
        size
        );
}

VulkanTransitionInfo VulkanPipelineBarrier::PackTransitionInfo() {
    VulkanTransitionInfo transitionInfo{};
    transitionInfo.m_imageMemoryBarriers = std::move(m_imageMemoryBarriers);
    transitionInfo.m_bufferMemoryBarriers = std::move(m_bufferMemoryBarriers);
    Reset();
    return transitionInfo;
}

void VulkanPipelineBarrier::Reset() {
    m_imageMemoryBarriers.clear();
    m_bufferMemoryBarriers.clear();
}