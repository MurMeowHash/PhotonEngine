#pragma once
#include "VulkanImageView.h"
#include "VulkanImageViewDescriptor.h"
#include "Pooling/CacheProvider.h"

class VulkanDevice;
class VulkanRHLTexture;

class VulkanImageViewCache : public CacheProvider<VulkanImageView, VulkanImageViewDescriptor> {
public:
    VulkanImageViewCache(VulkanDevice* vulkanDevice, VulkanRHLTexture* vulkanImage);

protected:
    VulkanImageView* CreateCached(const VulkanImageViewDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;

private:
    VulkanDevice* m_vulkanDevice;
    VulkanRHLTexture* m_vulkanImage;
};
