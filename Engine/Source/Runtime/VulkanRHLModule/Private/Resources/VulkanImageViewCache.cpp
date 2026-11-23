#include "../../Public/Resources/VulkanImageViewCache.h"

VulkanImageViewCache::VulkanImageViewCache(VulkanDevice *vulkanDevice, VulkanRHLTexture *vulkanImage)
: m_vulkanDevice(vulkanDevice), m_vulkanImage(vulkanImage) { }

VulkanImageView* VulkanImageViewCache::CreateCached(const VulkanImageViewDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) {
    VulkanImageViewCreateInfo createInfo;
    createInfo.m_vulkanDevice = m_vulkanDevice;
    createInfo.m_vulkanImage = m_vulkanImage;
    createInfo.m_desc = desc;
    return VulkanImageView::Create(createInfo, inOutCreateParams);
}