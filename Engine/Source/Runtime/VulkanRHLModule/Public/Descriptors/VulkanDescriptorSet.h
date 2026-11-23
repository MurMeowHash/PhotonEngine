#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "Pooling/CacheDescriptor.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "Pooling/CacheProvider.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include "VulkanDescriptorBindingType.h"
#include "StaticDelegate.h"

class VulkanDevice;

class VulkanDescriptorSetLayoutDescriptor : public CacheDescriptorImmutable {
public:
    VulkanDescriptorSetLayoutDescriptor(VulkanRHLShaderStage shaderStage,
        const std::vector<VulkanShaderResourceInterface>& resourceInterfaces);

    [[nodiscard]] VulkanRHLShaderStage GetShaderStage() const;
    [[nodiscard]] const std::vector<VulkanShaderResourceInterface>& GetResourceInterfaces() const;

    bool operator==(const VulkanDescriptorSetLayoutDescriptor& other) const;
protected:
    void GenerateIdentifier(CacheHasher& hasher) const override;
private:
    VulkanRHLShaderStage m_shaderStage;
    std::vector<VulkanShaderResourceInterface> m_resourceInterfaces;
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
    [[nodiscard]] uint32_t GetBindingsCount() const;
    [[nodiscard]] uint32_t GetBufferBindingsCount() const;
    [[nodiscard]] uint32_t GetImageBindingsCount() const;
    [[nodiscard]] const std::vector<vk::DescriptorSetLayoutBinding>& GetBindings() const;

private:
    vk::raii::DescriptorSetLayout m_handle = nullptr;
    VulkanDescriptorBindingTypesHandle m_bindingTypesHandle{};
    std::vector<vk::DescriptorSetLayoutBinding> m_bindings{};
    uint32_t m_bindingsCount{};
    uint32_t m_bufferBindingsCount{};
    uint32_t m_imageBindingsCount{};
};

struct VulkanDescriptorSetLayoutCacheCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanDescriptorSetLayoutCache : public CacheProvider<VulkanDescriptorSetLayout, VulkanDescriptorSetLayoutDescriptor> {
protected:
    VulkanDescriptorSetLayout* CreateCached(const VulkanDescriptorSetLayoutDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;

public:
    static VulkanDescriptorSetLayoutCache* Create(const VulkanDescriptorSetLayoutCacheCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
private:
    VulkanDevice* m_vulkanDevice = nullptr;
};

class VulkanDescriptorSetLayoutList {
public:
    void SetShaderStageCount(uint32_t shaderStageCount);
    void SetDescriptorSet(VulkanRHLShaderStage shaderStage, VulkanDescriptorSetLayout* descriptorSetLayout);
    void MarkEmptySlot(VulkanRHLShaderStage shaderStage);
    [[nodiscard]] bool IsSlotEmpty(VulkanRHLShaderStage shaderStage) const;
    void ForEach(const StaticDelegate<VulkanRHLShaderStage, VulkanDescriptorSetLayout*&>& action);
    void ForEach(const StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout*>& action) const;
    [[nodiscard]] uint32_t GetSize() const;

    bool operator==(const VulkanDescriptorSetLayoutList& other) const;
private:
    std::vector<VulkanDescriptorSetLayout*> m_layouts{};
    uint32_t m_emptySlotMask{};
};