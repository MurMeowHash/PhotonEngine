#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanGlobals.h"
#include "VulkanShaderDefinitions.h"
#include "VulkanSpirV.h"
#include <memory>
#include <unordered_map>
#include <vector>
#include <string>
#include <string_view>
#include <functional>
#include "Resources/VulkanRHLResourceDefinitions.h"

namespace Vulkan {
    struct UniformResourceName {
        std::string_view m_resourceName;
        std::string_view m_memberName;
    };

    inline UniformResourceName ParseUniformResourceName(std::string_view rawResourceName) {
        const size_t separator = rawResourceName.find('_');
        if (separator == std::string_view::npos)
            return {rawResourceName, {}};

        return {rawResourceName.substr(0, separator), rawResourceName.substr(separator + 1)};
    }

    inline VulkanRHLShaderBindingType TranslateVulkanDescriptorTypeToRHL(vk::DescriptorType descriptorType) {
        switch (descriptorType) {
            case vk::DescriptorType::eUniformBuffer:
                return VulkanRHLShaderBindingType::UniformBuffer;
            case vk::DescriptorType::eSampledImage:
                return VulkanRHLShaderBindingType::Texture;
            case vk::DescriptorType::eSampler:
                return VulkanRHLShaderBindingType::Sampler;
            default:
                throw std::runtime_error("");
        }
    }

    [[nodiscard]] inline bool CheckBindingTypeCorrespondsUniformResourceType(VulkanRHLShaderBindingType bindingType,
        VulkanRHLUniformBufferMemberType uniformMemberType) {
        switch (bindingType) {
            case VulkanRHLShaderBindingType::Sampler:
                return uniformMemberType == VulkanRHLUniformBufferMemberType::Sampler;
            case VulkanRHLShaderBindingType::Texture:
                return uniformMemberType == VulkanRHLUniformBufferMemberType::Texture;
            default:
                return false;
        }
    }
}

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
    uint32_t m_resourceIndex;
};

struct VulkanReflectionResult {
    VulkanSpirVView m_spirVView;
    VulkanShaderMetaData m_shaderMetaData;
    std::unique_ptr<VulkanShaderReflectModule> m_shaderReflectModule;
};

struct VulkanRHLShaderBinding {
    uint32_t m_bindingIndex;
    uint32_t m_resourceIndexListIndex;
    VulkanRHLShaderBindingType m_bindingType;
};

struct VulkanRHLShaderResource {
    std::vector<VulkanRHLShaderBinding> m_bindings;
    const VulkanRHLUniformBufferLayout* m_boundBufferLayout;
};

class VulkanRHLShaderResourceTable {
public:
    void Reserve(uint32_t resourceCount);
    uint32_t AddResourceBinding(std::string_view resourceName, const VulkanRHLUniformBufferLayout* boundBufferLayout,
        const VulkanRHLShaderBinding& binding);

    [[nodiscard]] const VulkanRHLShaderResource& GetShaderResource(uint32_t resourceIndex) const {
        assert(resourceIndex < m_resources.size());
        return m_resources[resourceIndex];
    }

    [[nodiscard]] uint32_t GetShaderResourceCount() const {
        return m_resources.size();
    }

    uint32_t GetShaderResourceIndex(std::string_view resourceName) const {
        auto resourceIterator = m_resourceNameToIndexMap.find(resourceName);
        if (resourceIterator == m_resourceNameToIndexMap.end())
            return UINT32_MAX;

        return resourceIterator->second;
    }

private:
    struct ResourceNameHasher {
        using is_transparent = void;

        size_t operator()(std::string_view resourceName) const noexcept {
            return std::hash<std::string_view>{}(resourceName);
        }
    };

    std::vector<VulkanRHLShaderResource> m_resources;
    std::unordered_map<std::string, uint32_t, ResourceNameHasher, std::equal_to<>> m_resourceNameToIndexMap;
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

    [[nodiscard]] uint32_t ResolveResourceIndex(std::string_view resourceName) const {
        return m_resourceTable.GetShaderResourceIndex(resourceName);
    }

    [[nodiscard]] uint32_t ResolveResourceIndex(const VulkanRHLUniformBufferLayout* bufferLayout) const {
        for (uint32_t resourceIndex = 0u; resourceIndex < m_resourceTable.GetShaderResourceCount(); resourceIndex++) {
            if (m_resourceTable.GetShaderResource(resourceIndex).m_boundBufferLayout == bufferLayout)
                return resourceIndex;
        }

        return UINT32_MAX;
    }

    [[nodiscard]] const VulkanRHLShaderResource& ResolveShaderResource(uint32_t resourceIndex) const {
        return m_resourceTable.GetShaderResource(resourceIndex);
    }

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
    VulkanRHLShaderResourceTable m_resourceTable{};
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