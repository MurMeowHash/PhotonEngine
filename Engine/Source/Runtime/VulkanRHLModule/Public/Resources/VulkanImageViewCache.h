#pragma once
#include "VulkanImageView.h"
#include "VulkanImageViewDescriptor.h"
#include "Caches/CacheProvider.h"

class VulkanDevice;
class VulkanRHLTexture;

class VulkanImageViewCache : public CacheProvider<VulkanImageView, VulkanImageViewDescriptor> {
public:
    VulkanImageViewCache(VulkanDevice* vulkanDevice, VulkanRHLTexture* vulkanImage);

protected:
    VulkanImageView* CreateCached(const VulkanImageViewDescriptor &desc, void *allocatedMemory) override;

private:
    VulkanDevice* m_vulkanDevice;
    VulkanRHLTexture* m_vulkanImage;
};
