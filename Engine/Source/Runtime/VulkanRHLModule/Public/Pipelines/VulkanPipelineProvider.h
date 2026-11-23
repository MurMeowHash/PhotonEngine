#pragma once
#include "Pooling/CacheProvider.h"
#include "VulkanRHLPipelineDescriptor.h"
#include "VulkanGraphicsPipeline.h"

class VulkanDevice;

struct VulkanGraphicsPipelineProviderCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanGraphicsPipelineProvider final : public CacheProvider<VulkanGraphicsPipeline, VulkanRHLGraphicsPipelineDescriptor> {
public:
    static VulkanGraphicsPipelineProvider* Create(const VulkanGraphicsPipelineProviderCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
protected:
    VulkanGraphicsPipeline* CreateCached(const VulkanRHLGraphicsPipelineDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};