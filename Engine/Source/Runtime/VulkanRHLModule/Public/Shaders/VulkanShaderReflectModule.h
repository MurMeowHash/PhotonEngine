#pragma once

#include "VulkanShaderDefinitions.h"
#include "VulkanSpirV.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include <spirv_reflect.h>

struct VulkanShaderReflectModuleCreateInfo {
    VulkanSpirVView m_spirVView;
};

struct VulkanShaderDescriptorBinding {
    vk::DescriptorType m_descriptorType;
};

struct VulkanShaderResourceInput {
    std::vector<SpvReflectDescriptorSet*> m_descriptorSets;
    std::vector<SpvReflectDescriptorBinding*> m_descriptorBindings;
};

class VulkanShaderReflectModule {
public:
    ~VulkanShaderReflectModule();
    static VulkanShaderReflectModule* Create(const VulkanShaderReflectModuleCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] Photon::Result ReflectDescriptorSets(std::vector<SpvReflectDescriptorSet*>& outDescriptorSets) const;
    [[nodiscard]] Photon::Result ReflectInputVariables(std::vector<VulkanShaderVertexAttribute>& outShaderInputVariables) const;
    void ChangeDescriptorSetIndex(SpvReflectDescriptorSet* descriptorSet, uint32_t index);
    void ChangeDescriptorBindingIndex(SpvReflectDescriptorBinding* descriptorBinding, uint32_t bindingIndex, uint32_t setIndex);
    [[nodiscard]] VulkanSpirVView GetReflectionSpirVView() const;
private:
    SpvReflectShaderModule m_handle{};

    static VulkanRHLShaderSemantic TranslateSemanticToRHL(const char* semantic);
    static VulkanRHLShaderFormat TranslateReflectFormatToRHL(SpvReflectFormat spvFormat);
};