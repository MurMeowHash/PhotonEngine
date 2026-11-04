#include "../../../Public/PipelineState/GFX/VulkanGraphicsDescriptorsPipelineStateProperty.h"
#include "VulkanRHLCommandWorkContext.h"
#include "Pipelines/VulkanGraphicsPipeline.h"
#include "PipelineState/GFX/VulkanGraphicsPipelineStateProperty.h"
#include "Pipelines/VulkanPipelineLayout.h"

void VulkanGraphicsDescriptorsPipelineStateProperty::Initialize() {
    m_gfxPipelineStateProperty->m_onPropertyChanged += &m_onGfxPipelineChangedDelegate;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::Dispose() {
    m_gfxPipelineStateProperty->m_onPropertyChanged -= &m_onGfxPipelineChangedDelegate;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::Invalidate() {
    m_isBindingsDirty = true;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::Reset() {
    m_isBindingsDirty = false;
    m_currentPipelineLayout = nullptr;
    m_descriptorSetsDirtyMask = 0;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::Record(VulkanPipelineStateRecordContext &recordContext) {
    if (m_currentPipelineLayout != nullptr && m_isBindingsDirty) {
        const VulkanDescriptorSetLayoutList& descSetLayoutList = m_currentPipelineLayout->GetDescriptorSetLayoutList();
        descSetLayoutList.ForEach(
        StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout *>(
            [this, &recordContext, &descSetLayoutList](VulkanRHLShaderStage shaderStage, const VulkanDescriptorSetLayout* layout) {
                VulkanDescriptorSetAllocation allocation =
                    recordContext.m_workContext->GetDescriptorSetAllocator()->AllocateDescriptorSets({layout, 1});

                if (allocation.IsValid()) {
                    m_boundDescriptorSets[shaderStage] = allocation.m_descriptorSets[0];
                    if (IsDescriptorSetDirty(shaderStage) && !descSetLayoutList.IsSlotEmpty(shaderStage))
                        m_descriptorSetWriters[shaderStage].Commit(recordContext.m_vulkanDevice, allocation.m_descriptorSets[0]);
                }
            }));

        recordContext.m_workContext->GetCommandBuffer()->GetHandle().bindDescriptorSets(
            recordContext.m_pipelineBindPoint,
            m_currentPipelineLayout->GetHandle(),
            0,
            m_boundDescriptorSets.size(),
            m_boundDescriptorSets.data(),
            0,
            nullptr
            );
    }
}

void VulkanGraphicsDescriptorsPipelineStateProperty::SetUniformBuffer(VulkanRHLShaderStage shaderStage,
                                                              VulkanRHLUniformBuffer *rhlUniformBuffer, uint32_t bindingIndex) {
    assert(shaderStage != VulkanRHLShaderStage::GFXStagesCount);
    const bool writeChanged = m_descriptorSetWriters[shaderStage].WriteUniformBuffer(rhlUniformBuffer->GetBackingHandle(), bindingIndex);
    if (writeChanged)
        MarkDescSetsDirty(shaderStage);
}

void VulkanGraphicsDescriptorsPipelineStateProperty::InjectProperties(VulkanGraphicsPipelineStateProperty* gfxPipelineStateProperty) {
    m_gfxPipelineStateProperty = gfxPipelineStateProperty;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::MarkDescSetsDirty(VulkanRHLShaderStage shaderStage) {
    m_descriptorSetsDirtyMask |= 1 << shaderStage;
    m_isBindingsDirty = true;
}

void VulkanGraphicsDescriptorsPipelineStateProperty::OnGFXPipelineChanged(VulkanGraphicsPipeline *pipeline) {
    VulkanPipelineLayout* changedLayout = pipeline->GetPipelineLayout();
    if (m_currentPipelineLayout == changedLayout)
        return;

    m_isBindingsDirty = true;
    m_currentPipelineLayout = changedLayout;

    const VulkanDescriptorSetLayoutList& descSetLayoutList = m_currentPipelineLayout->GetDescriptorSetLayoutList();
    descSetLayoutList.ForEach(
        StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout *>(
            [this, &descSetLayoutList](VulkanRHLShaderStage shaderStage, const VulkanDescriptorSetLayout* layout) {
                if (!descSetLayoutList.IsSlotEmpty(shaderStage))
                    m_descriptorSetWriters[shaderStage].AssignDescriptorSetLayout(layout);
            }));
}

bool VulkanGraphicsDescriptorsPipelineStateProperty::IsDescriptorSetDirty(VulkanRHLShaderStage shaderStage) const {
    return m_descriptorSetsDirtyMask & 1 << shaderStage;
}