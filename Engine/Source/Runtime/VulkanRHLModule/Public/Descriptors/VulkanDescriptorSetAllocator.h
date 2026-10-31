#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan.hpp>
#include <unordered_map>
#include "VulkanDescriptorBindingType.h"
#include <queue>
#include "FactoryGlobals.h"
#include "CoreGlobals.h"

class VulkanDevice;

struct VulkanDescriptorSetAllocatorCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanDescriptorSetAllocator {
public:
    static VulkanDescriptorSetAllocator* Create(const VulkanDescriptorSetAllocatorCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void AllocateDescriptorSet(const VulkanDescriptorBindingTypesHandle& typesHandle);
private:
    VulkanDevice* m_vulkanDevice = nullptr;

    std::unordered_map<VulkanDescriptorBindingTypesHandle, VulkanDescriptorPoolNode> m_poolNodes;
};