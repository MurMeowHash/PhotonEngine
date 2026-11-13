#pragma once
#include "Caches/CacheProvider.h"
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
    VulkanGraphicsPipeline* CreateCached(const VulkanRHLGraphicsPipelineDescriptor &desc, void *allocatedMemory) override;

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};