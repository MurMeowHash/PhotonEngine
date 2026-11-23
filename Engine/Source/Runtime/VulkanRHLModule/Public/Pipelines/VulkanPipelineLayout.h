#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "Pooling/CacheProvider.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "Descriptors/VulkanDescriptorSet.h"

class VulkanPipelineLayoutDescriptor : public CacheDescriptorImmutable {
public:
    explicit VulkanPipelineLayoutDescriptor(const VulkanDescriptorSetLayoutList& descriptorSetLayoutList);

    const VulkanDescriptorSetLayoutList& GetDescriptorSetLayoutList() const;

    bool operator==(const VulkanPipelineLayoutDescriptor& other) const;
protected:
    void GenerateIdentifier(CacheHasher& hasher) const override;
private:
    VulkanDescriptorSetLayoutList m_descriptorSetLayoutList;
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

class VulkanPipelineLayoutCache : public CacheProvider<VulkanPipelineLayout, VulkanPipelineLayoutDescriptor> {
protected:
    VulkanPipelineLayout* CreateCached(const VulkanPipelineLayoutDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;

public:
    static VulkanPipelineLayoutCache* Create(const VulkanPipelineLayoutCacheCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};