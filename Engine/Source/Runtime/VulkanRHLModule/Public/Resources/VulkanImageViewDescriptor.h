#pragma once
#include "Pooling/CacheDescriptor.h"
#include "vulkan/vulkan.hpp"

class VulkanImageViewDescriptor : public CacheDescriptorImmutable {
public:
    VulkanImageViewDescriptor() = default;
    VulkanImageViewDescriptor(vk::ImageViewType viewType, vk::Format format,
        vk::ComponentMapping components, vk::ImageSubresourceRange subresourceRange)
    : m_viewType(viewType), m_format(format), m_components(components), m_subresourceRange(subresourceRange) { }

    vk::ImageViewType m_viewType;
    vk::Format m_format;
    vk::ComponentMapping m_components;
    vk::ImageSubresourceRange m_subresourceRange;

    bool operator==(const VulkanImageViewDescriptor& other) const {
        return m_viewType == other.m_viewType
            && m_format == other.m_format
            && m_components == other.m_components
            && m_subresourceRange == other.m_subresourceRange;
    }

protected:
    void GenerateIdentifier(CacheHasher& hasher) const override {
        hasher.Combine(m_viewType)
            .Combine(m_format)
            .Combine(m_components.r)
            .Combine(m_components.g)
            .Combine(m_components.b)
            .Combine(m_components.a)
            .Combine(static_cast<VkImageAspectFlags>(m_subresourceRange.aspectMask))
            .Combine(m_subresourceRange.baseMipLevel)
            .Combine(m_subresourceRange.levelCount)
            .Combine(m_subresourceRange.baseArrayLayer)
            .Combine(m_subresourceRange.layerCount);
    }
};
