#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanGlobals.h"
#include "VulkanShaderDefinitions.h"
#include "VulkanSpirV.h"
#include <memory>

class VulkanDevice;
class VulkanShaderReflectModule;
class VulkanDescriptorSetLayout;

struct VulkanRHLShaderCreateInfo {
    VulkanDevice* m_vulkanDevice;
    VulkanSpirV m_spirVCode;
    VulkanRHLShaderStage m_shaderStage;
    const char* m_shaderEntryName;
};

struct VulkanShaderGlobalSlotEntry {
    uint32_t m_slot;
    uint32_t m_binding;
};

struct VulkanReflectionResult {
    VulkanSpirVView m_spirVView;
    VulkanShaderMetaData m_shaderMetaData;
    std::unique_ptr<VulkanShaderReflectModule> m_shaderReflectModule;
};

class VulkanRHLShader {
public:
    virtual ~VulkanRHLShader() = default;
    template<std::derived_from<VulkanRHLShader> TVulkanShader>
    static TVulkanShader* Create(const VulkanRHLShaderCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) {
        TVulkanShader* instance = Photon::AllocateObject<TVulkanShader>(inOutCreateParams);
        Photon::Result createResult = instance->CreateInternal(createInfo);
        Photon::PushResult(createResult, inOutCreateParams);
        return instance;
    }

    [[nodiscard]] vk::ShaderModule GetHandle() const;
    [[nodiscard]] const VulkanShaderMetaData& GetMetaData() const;
    [[nodiscard]] vk::ShaderStageFlagBits GetVulkanShaderStage() const;
    [[nodiscard]] VulkanRHLShaderStage GetShaderStage() const;
    [[nodiscard]] const char* GetEntryName() const;
    [[nodiscard]] VulkanDescriptorSetLayout* GetDescriptorSetLayout() const;
    [[nodiscard]] uint32_t ResolveBindingIndex(std::string_view bindingName) const;
    [[nodiscard]] uint32_t GetGlobalSlotsCount() const {
        return m_globalSlots.size();
    }

    [[nodiscard]] VulkanShaderGlobalSlotEntry GetGlobalSlotEntry(uint32_t index) const {
        assert(index < m_globalSlots.size());
        return m_globalSlots[index];
    }

private:
    vk::raii::ShaderModule m_handle = nullptr;
    VulkanRHLShaderStage m_shaderStage{};
    vk::ShaderStageFlagBits m_vulkanShaderStage{};
    VulkanShaderMetaData m_metaData{};
    const char* m_entryName{};
    VulkanDescriptorSetLayout* m_descriptorSetLayout = nullptr;
    std::vector<VulkanShaderGlobalSlotEntry> m_globalSlots{};

    [[nodiscard]] Photon::Result CreateInternal(const VulkanRHLShaderCreateInfo& createInfo);
    [[nodiscard]] static Photon::Result ProcessReflection(const VulkanSpirVView& srcSpirVView, VulkanRHLShaderStage shaderStage,
        VulkanReflectionResult& outReflectionResult);
};

struct VulkanRHLTypedShaderCreateInfo {
    VulkanDevice* m_vulkanDevice;
    VulkanSpirV m_spirVCode;
    const char* m_shaderEntryName;
};

class VulkanRHLVertexShader : public VulkanRHLShader {
public:
    static VulkanRHLVertexShader* Create(const VulkanRHLTypedShaderCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
};

class VulkanRHLFragmentShader : public VulkanRHLShader {
public:
    static VulkanRHLFragmentShader* Create(const VulkanRHLTypedShaderCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
};