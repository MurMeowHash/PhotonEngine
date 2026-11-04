#include "../Public/PipelineState/GFX/VulkanGraphicsPipelineState.h"

VulkanGraphicsPipelineState::VulkanGraphicsPipelineState(VulkanDevice* vulkanDevice)
: VulkanPipelineState(vulkanDevice) {
    m_pipelineBlueprint.Create(&m_pipeline, &m_viewport, &m_scissor, &m_vertexStream, &m_descriptors);

    for (IVulkanPipelineStateProperty* property : m_properties)
        property->Initialize();
}

void VulkanGraphicsPipelineState::SetGraphicsPipeline(VulkanGraphicsPipeline *graphicsPipeline) {
    m_pipeline.SetProperty(graphicsPipeline);
}

void VulkanGraphicsPipelineState::SetViewport(const vk::Viewport &viewport) {
    m_viewport.SetProperty(viewport);
}

void VulkanGraphicsPipelineState::SetScissor(const vk::Rect2D &scissor) {
    m_scissor.SetProperty(scissor);
}

void VulkanGraphicsPipelineState::SetVertexStream(uint32_t streamSource, VulkanRHLBuffer *vertexBuffer) {
    m_vertexStream.SetVertexStream(streamSource, vertexBuffer);
}

void VulkanGraphicsPipelineState::SetUniformBuffer(VulkanRHLShaderStage shaderStage,
    VulkanRHLUniformBuffer *rhlUniformBuffer, uint32_t bindingIndex) {
    m_descriptors.SetUniformBuffer(shaderStage, rhlUniformBuffer, bindingIndex);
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