#pragma once

#include "../IVulkanPipelineStateProperty.h"
#include <array>
#include "Descriptors/VulkanDescriptorSetWriter.h"
#include "Resources/VulkanRHLBuffer.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include "ObjectDelegate.h"
#include "Resources/VulkanResourceUtils.h"
#include "Resources/VulkanRHLSampler.h"
#include "Resources/VulkanRHLTexture.h"

class VulkanGraphicsPipelineStateProperty;
class VulkanGraphicsPipeline;
class VulkanPipelineLayout;

class VulkanGraphicsDescriptorsPipelineStateProperty : public IVulkanPipelineStateProperty {
public:
    void Initialize() override;
    void Dispose() override;

    void Invalidate() override;
    void Reset() override;
    void Record(VulkanPipelineStateRecordContext &recordContext) override;

public:
    void SetUniformBuffer(VulkanRHLShaderStage shaderStage, VulkanRHLUniformBuffer* rhlUniformBuffer, uint32_t bindingIndex) {
        assert(shaderStage != VulkanRHLShaderStage::GFXStagesCount);
        CheckMarkDirty(m_descriptorSetWriters[shaderStage].WriteUniformBuffer(rhlUniformBuffer->GetBackingHandle(), bindingIndex));
    }

    void SetSampler(VulkanRHLShaderStage shaderStage, VulkanRHLSampler* rhlSampler, uint32_t bindingIndex) {
        assert(shaderStage != VulkanRHLShaderStage::GFXStagesCount);
        CheckMarkDirty(m_descriptorSetWriters[shaderStage].WriteSampler(rhlSampler->GetHandle(), bindingIndex));
    }

    void SetTexture(VulkanRHLShaderStage shaderStage, VulkanRHLTexture* rhlTexture, uint32_t bindingIndex) {
        assert(shaderStage != VulkanRHLShaderStage::GFXStagesCount);
        CheckMarkDirty(m_descriptorSetWriters[shaderStage].WriteImageView(rhlTexture->GetDefaultImageView(),
            Vulkan::GetDefaultLayout(rhlTexture, VulkanRHLPipelineUsage::GFXShaderRead), bindingIndex));
    }

    void InjectProperties(VulkanGraphicsPipelineStateProperty* gfxPipelineStateProperty);
private:
    VulkanGraphicsPipelineStateProperty* m_gfxPipelineStateProperty = nullptr;

    std::array<VulkanDescriptorSetWriter, VulkanRHLShaderStage::GFXStagesCount> m_descriptorSetWriters;
    std::array<vk::DescriptorSet, VulkanRHLShaderStage::GFXStagesCount> m_boundDescriptorSets{nullptr};
    bool m_isBindingsDirty{};
    VulkanPipelineLayout* m_currentPipelineLayout = nullptr;

    ObjectDelegate<VulkanGraphicsDescriptorsPipelineStateProperty, VulkanGraphicsPipeline*> m_onGfxPipelineChangedDelegate =
        ObjectDelegate<VulkanGraphicsDescriptorsPipelineStateProperty, VulkanGraphicsPipeline*>(this, &VulkanGraphicsDescriptorsPipelineStateProperty::OnGFXPipelineChanged);

    void OnGFXPipelineChanged(VulkanGraphicsPipeline* pipeline);
    void CheckMarkDirty(bool writeChanged) {
        if (writeChanged)
            m_isBindingsDirty = true;
    }
};
