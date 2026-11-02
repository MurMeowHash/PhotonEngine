#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "Blueprints/BlueprintDescriptor.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "Blueprints/BlueprintProvider.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include "VulkanDescriptorBindingType.h"

class VulkanDevice;

class VulkanDescriptorSetLayoutDescriptor : public BlueprintDescriptor {
public:
    [[nodiscard]] size_t GetIdentifier() const override;
public:
    VulkanDescriptorSetLayoutDescriptor(VulkanRHLShaderStage shaderStage,
        const std::vector<VulkanShaderResourceInterface>& resourceInterfaces);

    [[nodiscard]] VulkanRHLShaderStage GetShaderStage() const;
    [[nodiscard]] const std::vector<VulkanShaderResourceInterface>& GetResourceInterfaces() const;

    bool operator==(const VulkanDescriptorSetLayoutDescriptor& other) const;
private:
    VulkanRHLShaderStage m_shaderStage;
    std::vector<VulkanShaderResourceInterface> m_resourceInterfaces;

    size_t m_descHash;

    void GenerateDescHash();
};

struct VulkanDescriptorSetLayoutCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanDescriptorSetLayoutDescriptor* m_descriptor;
};

class VulkanDescriptorSetLayout {
public:
    static VulkanDescriptorSetLayout* Create(const VulkanDescriptorSetLayoutCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] vk::DescriptorSetLayout GetHandle() const;
    [[nodiscard]] const VulkanDescriptorBindingTypesHandle& GetBindingTypesHandle() const;

private:
    vk::raii::DescriptorSetLayout m_handle = nullptr;
    VulkanDescriptorBindingTypesHandle m_bindingTypesHandle{};
};

struct VulkanDescriptorSetLayoutCacheCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanDescriptorSetLayoutCache : public BlueprintProvider<VulkanDescriptorSetLayout, VulkanDescriptorSetLayoutDescriptor> {
protected:
    VulkanDescriptorSetLayout* CreateBlueprint(const VulkanDescriptorSetLayoutDescriptor &desc, void *allocatedMemory) override;

public:
    static VulkanDescriptorSetLayoutCache* Create(const VulkanDescriptorSetLayoutCacheCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
private:
    VulkanDevice* m_vulkanDevice = nullptr;
};