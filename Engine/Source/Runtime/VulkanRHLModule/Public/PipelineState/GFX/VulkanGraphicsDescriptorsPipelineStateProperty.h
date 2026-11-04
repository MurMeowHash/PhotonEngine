#pragma once

#include "../IVulkanPipelineStateProperty.h"
#include <array>
#include "Descriptors/VulkanDescriptorSetWriter.h"
#include "Resources/VulkanRHLBuffer.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include "ObjectDelegate.h"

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
    void SetUniformBuffer(VulkanRHLShaderStage shaderStage, VulkanRHLUniformBuffer* rhlUniformBuffer, uint32_t bindingIndex);

    void InjectProperties(VulkanGraphicsPipelineStateProperty* gfxPipelineStateProperty);
private:
    VulkanGraphicsPipelineStateProperty* m_gfxPipelineStateProperty = nullptr;

    std::array<VulkanDescriptorSetWriter, VulkanRHLShaderStage::GFXStagesCount> m_descriptorSetWriters;
    std::array<vk::DescriptorSet, VulkanRHLShaderStage::GFXStagesCount> m_boundDescriptorSets{nullptr};
    uint32_t m_descriptorSetsDirtyMask{};
    bool m_isBindingsDirty{};
    VulkanPipelineLayout* m_currentPipelineLayout = nullptr;

    ObjectDelegate<VulkanGraphicsDescriptorsPipelineStateProperty, VulkanGraphicsPipeline*> m_onGfxPipelineChangedDelegate =
        ObjectDelegate<VulkanGraphicsDescriptorsPipelineStateProperty, VulkanGraphicsPipeline*>(this, &VulkanGraphicsDescriptorsPipelineStateProperty::OnGFXPipelineChanged);

    void MarkDescSetsDirty(VulkanRHLShaderStage shaderStage);
    void OnGFXPipelineChanged(VulkanGraphicsPipeline* pipeline);
    [[nodiscard]] bool IsDescriptorSetDirty(VulkanRHLShaderStage shaderStage) const;
};
