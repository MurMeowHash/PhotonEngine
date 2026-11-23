#pragma once

#include <unordered_map>
#include "VulkanDescriptorBindingType.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include <Descriptors/VulkanDescriptorPool.h>
#include "Pooling/Pools.h"

class VulkanDevice;

struct VulkanTemporaryDescriptorSetAllocatorCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanTemporaryDescriptorSetAllocator {
public:
    static VulkanTemporaryDescriptorSetAllocator* Create(const VulkanTemporaryDescriptorSetAllocatorCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] VulkanDescriptorSetAllocation AllocateDescriptorSets(const VulkanDescriptorSetAllocationRequest& request);
    void Invalidate();
private:
    VulkanDevice* m_vulkanDevice = nullptr;

    std::unordered_map<VulkanDescriptorBindingTypesHandle, VulkanDescriptorPoolAllocator> m_descriptorPools{};
};

struct VulkanTemporaryDescriptorSetAllocatorPoolCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanTemporaryDescriptorSetAllocatorPool final : public BulkPool<VulkanTemporaryDescriptorSetAllocator> {
protected:
    void ResetObject(VulkanTemporaryDescriptorSetAllocator *object) override;
    VulkanTemporaryDescriptorSetAllocator* CreateObject(InOutCreateParams<Photon::Result> *inOutCreateParams) override;

public:
    VulkanTemporaryDescriptorSetAllocatorPool();

    static VulkanTemporaryDescriptorSetAllocatorPool* Create(const VulkanTemporaryDescriptorSetAllocatorPoolCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};