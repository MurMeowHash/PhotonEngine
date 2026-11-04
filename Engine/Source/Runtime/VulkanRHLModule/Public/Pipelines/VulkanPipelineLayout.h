#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "Blueprints/BlueprintProvider.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "Descriptors/VulkanDescriptorSet.h"

class VulkanPipelineLayoutDescriptor : public BlueprintDescriptor {
public:
    [[nodiscard]] size_t GetIdentifier() const override;

public:
    explicit VulkanPipelineLayoutDescriptor(const VulkanDescriptorSetLayoutList& descriptorSetLayoutList);

    const VulkanDescriptorSetLayoutList& GetDescriptorSetLayoutList() const;

    bool operator==(const VulkanPipelineLayoutDescriptor& other) const;
private:
    VulkanDescriptorSetLayoutList m_descriptorSetLayoutList;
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
    [[nodiscard]] const VulkanDescriptorSetLayoutList& GetDescriptorSetLayoutList() const;
private:
    vk::raii::PipelineLayout m_handle = nullptr;
    VulkanDescriptorSetLayoutList m_descriptorSetLayoutList;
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