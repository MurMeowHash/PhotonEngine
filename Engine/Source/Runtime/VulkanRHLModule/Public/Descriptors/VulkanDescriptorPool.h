#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "MemoryChunk.h"
#include "Descriptors/VulkanDescriptorBindingType.h"

class VulkanDevice;
class VulkanDescriptorSetLayout;

struct VulkanDescriptorPoolCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const std::vector<vk::DescriptorPoolSize>* m_descriptorPoolSizes;
    bool m_useBump;
    uint32_t m_maxSize;
};

struct VulkanDescriptorSetAllocationRequest {
    const VulkanDescriptorSetLayout* m_descriptorSetLayout;
    uint32_t m_setsCount;
};

struct VulkanDescriptorSetAllocation {
    std::vector<vk::DescriptorSet> m_descriptorSets;

    [[nodiscard]] bool IsValid() const {
        return !m_descriptorSets.empty();
    }
};

class VulkanDescriptorPool final : public MemoryChunkBase<VulkanDescriptorSetAllocationRequest, VulkanDescriptorSetAllocation> {
public:
    [[nodiscard]] bool TryAllocate(const VulkanDescriptorSetAllocationRequest &request,
        VulkanDescriptorSetAllocation &outAllocation) override;
    void Reset() override;

public:
    static VulkanDescriptorPool* Create(const VulkanDescriptorPoolCreateInfo& createInfo,
                                        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void ReturnDescriptorSets(const std::vector<vk::DescriptorSet>& descriptorSets);
private:
    VulkanDevice* m_vulkanDevice = nullptr;
    vk::raii::DescriptorPool m_handle = nullptr;
    bool m_useBump{};
};

struct VulkanDescriptorPoolAllocatorCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanDescriptorBindingTypesHandle* m_typesHandle;
    uint32_t m_maxSize;
};

class VulkanDescriptorPoolAllocator final : public MemoryChunkAllocator<VulkanDescriptorPool> {
protected:
    VulkanDescriptorPool* CreateChunk() override;

public:
    explicit VulkanDescriptorPoolAllocator(const VulkanDescriptorPoolAllocatorCreateInfo& createInfo);

private:
    VulkanDevice* m_vulkanDevice = nullptr;
    const VulkanDescriptorBindingTypesHandle* m_typesHandle = nullptr;
    uint32_t m_maxSize{};
};