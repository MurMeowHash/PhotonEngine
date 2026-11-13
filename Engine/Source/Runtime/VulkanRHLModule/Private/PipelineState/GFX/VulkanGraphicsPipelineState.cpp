#include "../Public/PipelineState/GFX/VulkanGraphicsPipelineState.h"

VulkanGraphicsPipelineState::VulkanGraphicsPipelineState(VulkanDevice* vulkanDevice)
: VulkanPipelineState(vulkanDevice) {
    m_pipelineBlueprint.Create(&m_pipeline, &m_viewport, &m_scissor, &m_vertexStream, &m_descriptors);

    for (IVulkanPipelineStateProperty* property : m_properties)
        property->Initialize();
}

VulkanGraphicsPipelineState::~VulkanGraphicsPipelineState() {
    for (IVulkanPipelineStateProperty* property : m_properties)
        property->Dispose();
}

void VulkanGraphicsPipelineState::Reset() {
    for (IVulkanPipelineStateProperty* property : m_properties)
        property->Reset();
}

void VulkanGraphicsPipelineState::CommitInternal(VulkanRHLCommandWorkContext* workContext) {
    VulkanPipelineStateRecordContext recordContext{};
    recordContext.m_vulkanDevice = m_vulkanDevice;
    recordContext.m_workContext = workContext;
    recordContext.m_pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
    m_pipeline.Record(recordContext);
    m_viewport.Record(recordContext);
    m_scissor.Record(recordContext);
    m_vertexStream.Record(recordContext);
    m_descriptors.Record(recordContext);
}

void VulkanGraphicsPipelineState::InvalidatePropertiesDirtyFlag() {
    m_pipeline.Invalidate();
    m_viewport.Invalidate();
    m_scissor.Invalidate();
    m_vertexStream.Invalidate();
    m_descriptors.Invalidate();
}