#include "../Public/VulkanRHLCommandBuffer.h"
#include "VulkanDynamicRHL.h"
#include "Resources/VulkanRHLBuffer.h"

using Photon::Vulkan::g_vulkanDynamicRHL;

VulkanRHLCommandBuffer::~VulkanRHLCommandBuffer() {
    delete m_rhlGraphicsWorkContext;
}

void VulkanRHLCommandBuffer::Reset() {
    m_rhlGraphicsWorkContext->Reset();
}

VulkanRHLGraphicsWorkContext* VulkanRHLCommandBuffer::GetGraphicsContext() const {
    return m_rhlGraphicsWorkContext;
}

void VulkanRHLCommandBuffer::Transition(const VulkanRHLResourceTransitionRequestBatch &transitionRequests) {
    VulkanRHLPendingTransition pendingTransition = g_vulkanDynamicRHL->CreateTransition(transitionRequests);
    if (pendingTransition.IsCrossPipeline()) {
        GetCommandWorkContext(pendingTransition.GetSrcPipeline())->BeginTransition(pendingTransition);
        GetCommandWorkContext(pendingTransition.GetDestPipeline())->EndTransition(pendingTransition);
    } else {
        GetCommandWorkContext(pendingTransition.GetSrcPipeline())->ExecMonoTransition(pendingTransition);
    }
}

void VulkanRHLCommandBuffer::Transition(VulkanRHLTextureTransition &&textureTransition) {
    VulkanRHLResourceTransitionRequestBatch transitionBatch{textureTransition.m_srcPipeline, textureTransition.m_destPipeline};
    transitionBatch.AddTextureTransitionRequest({textureTransition.m_rhlTexture, textureTransition.m_srcPipelineUsage, textureTransition.m_destPipelineUsage});
    Transition(transitionBatch);
}

void VulkanRHLCommandBuffer::SetViewport(const VulkanRHLViewportBounds &viewportRect) {
    m_rhlGraphicsWorkContext->SetViewport(viewportRect);
}

void VulkanRHLCommandBuffer::SetScissor(const UInt32Rect &scissorRect) {
    m_rhlGraphicsWorkContext->SetScissor(scissorRect);
}

void VulkanRHLCommandBuffer::BindPipeline(const VulkanRHLGraphicsPipelineDescriptor &pipelineDesc) {
    m_rhlGraphicsWorkContext->BindPipeline(pipelineDesc);
}

void VulkanRHLCommandBuffer::BindPipeline(const VulkanRHLRasterDescriptor &rasterDesc) {
    assert(!m_currentRenderPassState.IsEmpty());

    VulkanRHLPresentationStage pipelinePresentationStage{};
    uint32_t passColorAttachmentsCount = m_currentRenderPassState.GetColorAttachmentsCount();
    for (uint32_t attachmentIndex = 0u; attachmentIndex < passColorAttachmentsCount; attachmentIndex++)
        pipelinePresentationStage.m_colorAttachments.emplace_back(m_currentRenderPassState.GetColorAttachment(attachmentIndex).m_rhlTexture->GetFormat());

    if (m_currentRenderPassState.HasDepthAttachment())
        pipelinePresentationStage.m_depthAttachment = m_currentRenderPassState.GetDepthAttachment().m_rhlTexture->GetFormat();

    VulkanRHLGraphicsPipelineDescriptor pipelineDesc{};
    pipelineDesc
        .FromRasterDescriptor(rasterDesc)
        .AddPresentationStage(pipelinePresentationStage);

    BindPipeline(pipelineDesc);
}

void VulkanRHLCommandBuffer::BindVertexInput(VulkanRHLVertexInput* vertexInput) {
    m_rhlGraphicsWorkContext->BindVertexInput(vertexInput);
}

void VulkanRHLCommandBuffer::DrawPrimitive(uint32_t vertexCount) {
    m_rhlGraphicsWorkContext->DrawPrimitive(vertexCount);
}

void VulkanRHLCommandBuffer::DrawMeshIndexed(VulkanRHLBuffer *indexBuffer, uint32_t indexCount) {
    m_rhlGraphicsWorkContext->DrawMeshIndexed(indexBuffer, indexCount);
}

void VulkanRHLCommandBuffer::BeginRenderPass(const VulkanRHLRenderPassBeginInfo &passBeginInfo) {
    m_rhlGraphicsWorkContext->BeginRenderPass(passBeginInfo);

    m_currentRenderPassState.SetColorAttachmentsCount(passBeginInfo.m_colorAttachments.size());
    for (const VulkanRHLRenderPassAttachmentInput& colorAttachmentInput : passBeginInfo.m_colorAttachments)
        m_currentRenderPassState.AddColorAttachment({colorAttachmentInput.m_rhlTexture});

    if (passBeginInfo.m_depthAttachment.has_value())
        m_currentRenderPassState.SetDepthAttachment({passBeginInfo.m_depthAttachment->m_rhlTexture});
}

void VulkanRHLCommandBuffer::EndRenderPass() {
    m_currentRenderPassState.Clear();
    m_rhlGraphicsWorkContext->EndRenderPass();
}

void* VulkanRHLCommandBuffer::BeginWriteBuffer(VulkanRHLBuffer *rhlBuffer, const VulkanRHLBufferWriteInfo& writeInfo) {
    return rhlBuffer->BeginWrite(m_rhlGraphicsWorkContext, writeInfo);
}

void VulkanRHLCommandBuffer::EndWriteBuffer(VulkanRHLBuffer *rhlBuffer, const VulkanRHLBufferWriteInfo& writeInfo) {
    return rhlBuffer->EndWrite(m_rhlGraphicsWorkContext, writeInfo);
}

void VulkanRHLCommandBuffer::WriteUniformBuffer(VulkanRHLUniformBuffer *rhlUniformBuffer, const void *data,
    const VulkanRHLUniformResourceTableWrite& resourceTableWrite) {
    rhlUniformBuffer->Write(m_rhlGraphicsWorkContext, data, resourceTableWrite);
}

VulkanRHLTextureWrite VulkanRHLCommandBuffer::BeginWriteTexture(VulkanRHLTexture *rhlTexture, const VulkanRHLTextureWriteInfo &writeInfo) {
    return rhlTexture->BeginWrite(m_rhlGraphicsWorkContext, writeInfo);
}

void VulkanRHLCommandBuffer::EndWriteTexture(VulkanRHLTexture *rhlTexture, const VulkanRHLTextureWriteInfo &writeInfo) {
    rhlTexture->EndWrite(m_rhlGraphicsWorkContext, writeInfo);
}

void VulkanRHLCommandBuffer::SetUniformBuffer(VulkanRHLShader *rhlShader, VulkanRHLUniformBuffer *rhlUniformBuffer, uint32_t resourceIndex) {
    m_rhlGraphicsWorkContext->SetUniformBuffer(rhlShader, rhlUniformBuffer, resourceIndex);
}

void VulkanRHLCommandBuffer::SetSampler(VulkanRHLShader *rhlShader, VulkanRHLSampler *rhlSampler, uint32_t resourceIndex) {
    m_rhlGraphicsWorkContext->SetSampler(rhlShader, rhlSampler, resourceIndex);
}

void VulkanRHLCommandBuffer::SetTexture(VulkanRHLShader *rhlShader, VulkanRHLTexture *rhlTexture, uint32_t resourceIndex) {
    m_rhlGraphicsWorkContext->SetTexture(rhlShader, rhlTexture, resourceIndex);
}

void VulkanRHLCommandBuffer::SetGlobalUniformBuffer(VulkanRHLUniformBuffer *rhlUniformBuffer) {
    m_rhlGraphicsWorkContext->SetGlobalUniformBuffer(rhlUniformBuffer);
}

void VulkanRHLCommandBuffer::SetPipelineUniformBuffer(VulkanRHLUniformBuffer *rhlUniformBuffer) {
    m_rhlGraphicsWorkContext->SetPipelineUniformBuffer(rhlUniformBuffer);
}

void VulkanRHLCommandBuffer::SetPipelineSampler(VulkanRHLSampler *rhlSampler, std::string_view resourceName) {
    m_rhlGraphicsWorkContext->SetPipelineSampler(rhlSampler, resourceName);
}

void VulkanRHLCommandBuffer::SetPipelineTexture(VulkanRHLTexture *rhlTexture, std::string_view resourceName) {
    m_rhlGraphicsWorkContext->SetPipelineTexture(rhlTexture, resourceName);
}

void VulkanRHLCommandBuffer::AddCommandWorkContext(VulkanRHLCommandWorkContext *workContext) {
    m_commandWorkContexts[workContext->GetRHLPipeline()] = workContext;
}

VulkanRHLCommandWorkContext* VulkanRHLCommandBuffer::GetCommandWorkContext(VulkanRHLPipeline pipeline) const {
    auto workContextIterator = m_commandWorkContexts.find(pipeline);
    if (workContextIterator == m_commandWorkContexts.end())
        return nullptr;

    return workContextIterator->second;
}