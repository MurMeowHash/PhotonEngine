#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"

class VulkanDevice;

struct VulkanDescriptorPoolCreateInfo {
    VulkanDevice* m_vulkanDevice;
    std::vector<vk::DescriptorPoolSize> m_descriptorPoolSizes;
    bool m_useBump;
    uint32_t m_maxSize;
};

class VulkanDescriptorPool {
public:
    static VulkanDescriptorPool* Create(const VulkanDescriptorPoolCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] vk::DescriptorPool GetHandle() const;
private:
    vk::raii::DescriptorPool m_handle = nullptr;
};