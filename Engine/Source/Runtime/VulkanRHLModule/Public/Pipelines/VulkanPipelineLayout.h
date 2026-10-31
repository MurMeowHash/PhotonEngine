#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "Blueprints/BlueprintProvider.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"

class VulkanDescriptorSetLayout;

class VulkanPipelineLayoutDescriptor : public BlueprintDescriptor {
public:
    [[nodiscard]] size_t GetIdentifier() const override;

public:
    explicit VulkanPipelineLayoutDescriptor(const std::vector<VulkanDescriptorSetLayout*>& descriptorSetLayouts);

    const std::vector<VulkanDescriptorSetLayout*>& GetDescriptorSetLayouts() const;

    bool operator==(const VulkanPipelineLayoutDescriptor& other) const;
private:
    std::vector<VulkanDescriptorSetLayout*> m_descriptorSetLayouts;
    size_t m_descHash;

    void GenerateDescHash();
};

class VulkanDevice;

struct VulkanPipelineLayoutCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanPipelineLayoutDescriptor* m_descriptor;
};

class VulkanPipelineLayout {
public:
    static VulkanPipelineLayout* Create(const VulkanPipelineLayoutCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] vk::PipelineLayout GetHandle() const;
private:
    vk::raii::PipelineLayout m_handle = nullptr;
};

struct VulkanPipelineLayoutCacheCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanPipelineLayoutCache : public BlueprintProvider<VulkanPipelineLayout, VulkanPipelineLayoutDescriptor> {
protected:
    VulkanPipelineLayout* CreateBlueprint(const VulkanPipelineLayoutDescriptor &desc, void *allocatedMemory) override;

public:
    static VulkanPipelineLayoutCache* Create(const VulkanPipelineLayoutCacheCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};