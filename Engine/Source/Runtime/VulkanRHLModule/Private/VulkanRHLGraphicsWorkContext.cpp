#include "../Public/VulkanRHLGraphicsWorkContext.h"
#include "VulkanDynamicRHL.h"
#include "VulkanGlobals.h"
#include "Resources/VulkanRHLBuffer.h"
#include "VulkanUtils.h"

VulkanRHLGraphicsWorkContext::~VulkanRHLGraphicsWorkContext() {
    delete m_pendingGFXState;
}

void VulkanRHLGraphicsWorkContext::Reset() {
    VulkanRHLComputeWorkContext::Reset();
    m_pendingGFXState->Reset();
}

Photon::Result VulkanRHLGraphicsWorkContext::Execute() {
    Photon::Result execResult = VulkanRHLComputeWorkContext::Execute();
    m_pendingGFXState->Invalidate();
    return execResult;
}

VulkanRHLGraphicsWorkContext* VulkanRHLGraphicsWorkContext::Create([[maybe_unused]] const VulkanRHLGraphicsWorkContextCreateInfo &createInfo,
                                                                   InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLGraphicsWorkContext* instance = Photon::AllocateObject<VulkanRHLGraphicsWorkContext>(inOutCreateParams);
    Photon::Result initializeResult = instance->InitializeContext(VulkanRHLPipeline::Graphics);
    if (initializeResult != Photon::Result::Success) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return instance;
    }

    instance->m_pendingGFXState = new VulkanGraphicsPipelineState(instance->m_vulkanDevice);
    Photon::PushResult(initializeResult, inOutCreateParams);
    return instance;
}

void VulkanRHLGraphicsWorkContext::SetViewport(const VulkanRHLViewportRect &viewportRect) {
    m_pendingGFXState->SetViewport(vk::Viewport(viewportRect.m_minX, viewportRect.m_minY, viewportRect.m_maxX,
        viewportRect.m_maxY, viewportRect.m_minZ, viewportRect.m_maxZ));
}

void VulkanRHLGraphicsWorkContext::SetScissor(const VulkanRHLRect &scissorRect) {
    m_pendingGFXState->SetScissor(RHLRectToVulkan(scissorRect));
}

void VulkanRHLGraphicsWorkContext::BindPipeline(const VulkanRHLGraphicsPipelineDescriptor &pipelineDesc) {
    VulkanGraphicsPipeline* gfxPipeline = m_vulkanDevice->GetGFXPipeline(pipelineDesc);
    m_pendingGFXState->SetGraphicsPipeline(gfxPipeline);
    for (uint32_t shaderStage = 0; shaderStage < VulkanRHLShaderStage::GFXStagesCount; shaderStage++)
        ApplyGlobalUniformBuffers(static_cast<VulkanRHLShaderStage>(shaderStage), gfxPipeline);
}

void VulkanRHLGraphicsWorkContext::BindVertexInput(VulkanRHLVertexInput* vertexInput) {
    for (const VulkanRHLVertexStream& vertexStream : vertexInput->GetStreams())
        m_pendingGFXState->SetVertexStream(vertexStream.m_streamSource, vertexStream.m_streamBuffer, vertexStream.m_streamOffset);
}

void VulkanRHLGraphicsWorkContext::DrawPrimitive(uint32_t vertexCount) {
    m_pendingGFXState->Commit(this);
    GetCommandBuffer()->GetHandle().draw(vertexCount, 1, 0, 0);
}

void VulkanRHLGraphicsWorkContext::DrawMeshIndexed(VulkanRHLBuffer* indexBuffer, uint32_t indexCount) {
    m_pendingGFXState->Commit(this);
    VulkanBufferSlice indexBackingHandle = indexBuffer->GetBackingHandle();
    vk::CommandBuffer cmdBuffer = GetCommandBuffer()->GetHandle();
    cmdBuffer.bindIndexBuffer(
        indexBackingHandle.GetBuffer()->GetHandle(),
        indexBackingHandle.GetOffset(),
        Photon::Vulkan::GetIndexType(indexBuffer->GetElementSize())
        );

    cmdBuffer.drawIndexed(indexCount, 1, 0, 0, 0);
}

void VulkanRHLGraphicsWorkContext::BeginRenderPass(const VulkanRHLRenderPassBeginInfo &passBeginInfo) {
    std::vector<vk::RenderingAttachmentInfo> vulkanColorAttachments;
    vulkanColorAttachments.reserve(passBeginInfo.m_colorAttachments.size());

    for (const VulkanRHLRenderPassColorAttachmentInput& colorAttachmentInput : passBeginInfo.m_colorAttachments) {
        vk::RenderingAttachmentInfo attachmentInfo{};
        attachmentInfo.imageView = colorAttachmentInput.m_rhlTexture->GetDefaultImageView()->GetHandle();
        attachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        attachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        attachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
        attachmentInfo.clearValue = vk::ClearValue(vk::ClearColorValue(colorAttachmentInput.m_clearColor.r,
            colorAttachmentInput.m_clearColor.g, colorAttachmentInput.m_clearColor.b, colorAttachmentInput.m_clearColor.a));
        vulkanColorAttachments.emplace_back(attachmentInfo);
    }

    const VulkanRHLRenderPassDepthAttachmentInput& depthAttachment = passBeginInfo.m_depthAttachment;
    vk::RenderingAttachmentInfo depthAttachmentInfo{};
    depthAttachmentInfo.imageView = depthAttachment.m_depthTexture->GetDefaultImageView()->GetHandle();
    depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
    depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
    depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
    depthAttachmentInfo.clearValue = vk::ClearValue(vk::ClearDepthStencilValue(depthAttachment.m_clearValue));

    vk::RenderingInfo renderingInfo{};
    renderingInfo.renderArea = RHLRectToVulkan(passBeginInfo.m_renderAffectedRect);
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = vulkanColorAttachments.size();
    renderingInfo.pColorAttachments = vulkanColorAttachments.data();
    renderingInfo.pDepthAttachment = &depthAttachmentInfo;

    GetCommandBuffer()->GetHandle().beginRendering(&renderingInfo);
}

void VulkanRHLGraphicsWorkContext::EndRenderPass() {
    GetCommandBuffer()->GetHandle().endRendering();
}

void VulkanRHLGraphicsWorkContext::SetUniformBuffer(VulkanRHLShader *rhlShader, VulkanRHLUniformBuffer *rhlUniformBuffer, uint32_t resourceIndex) {
    const VulkanRHLShaderResource& shaderResource = rhlShader->ResolveShaderResource(resourceIndex);
    VulkanRHLShaderStage shaderStage = rhlShader->GetShaderStage();
    for (const VulkanRHLShaderBinding& binding : shaderResource.m_bindings) {
        switch (binding.m_bindingType) {
            case VulkanRHLShaderBindingType::UniformBuffer:
                m_pendingGFXState->SetUniformBuffer(
                    shaderStage,
                    rhlUniformBuffer,
                    binding.m_bindingIndex
                    );
                break;
            case VulkanRHLShaderBindingType::Sampler:
                m_pendingGFXState->SetSampler(
                    shaderStage,
                    static_cast<VulkanRHLSampler*>(rhlUniformBuffer->GetResourceFromTable(binding.m_resourceIndexListIndex)),
                    binding.m_bindingIndex
                    );
                break;
            case VulkanRHLShaderBindingType::Texture:
                m_pendingGFXState->SetTexture(
                    shaderStage,
                    static_cast<VulkanRHLTexture*>(rhlUniformBuffer->GetResourceFromTable(binding.m_resourceIndexListIndex)),
                    binding.m_bindingIndex
                    );
                break;
            default:
                throw std::runtime_error("");
        }
    }
}

void VulkanRHLGraphicsWorkContext::SetSampler(VulkanRHLShader *rhlShader, VulkanRHLSampler *rhlSampler, uint32_t resourceIndex) {
    m_pendingGFXState->SetSampler(rhlShader->GetShaderStage(), rhlSampler, rhlShader->ResolveShaderResource(resourceIndex).m_bindings[0].m_bindingIndex);
}

void VulkanRHLGraphicsWorkContext::SetTexture(VulkanRHLShader* rhlShader, VulkanRHLTexture* rhlTexture, uint32_t resourceIndex) {
    m_pendingGFXState->SetTexture(rhlShader->GetShaderStage(), rhlTexture, rhlShader->ResolveShaderResource(resourceIndex).m_bindings[0].m_bindingIndex);
}

void VulkanRHLGraphicsWorkContext::SetPipelineUniformBuffer(VulkanRHLUniformBuffer *rhlUniformBuffer) {
    VulkanGraphicsPipeline* gfxPipeline = m_pendingGFXState->GetGraphicsPipeline();
    assert(gfxPipeline);
    for (VulkanRHLShader* pipelineShader : gfxPipeline->GetShaderPipeline().GetShaderList()) {
        uint32_t uniformBufferIndex = pipelineShader->ResolveResourceIndex(rhlUniformBuffer->GetLayout());
        if (uniformBufferIndex != UINT32_MAX)
            SetUniformBuffer(pipelineShader, rhlUniformBuffer, uniformBufferIndex);
    }
}

void VulkanRHLGraphicsWorkContext::SetPipelineSampler(VulkanRHLSampler *rhlSampler, std::string_view resourceName) {
    VulkanGraphicsPipeline* gfxPipeline = m_pendingGFXState->GetGraphicsPipeline();
    assert(gfxPipeline);
    for (VulkanRHLShader* pipelineShader : gfxPipeline->GetShaderPipeline().GetShaderList()) {
        uint32_t samplerIndex = pipelineShader->ResolveResourceIndex(resourceName);
        if (samplerIndex != UINT32_MAX)
            SetSampler(pipelineShader, rhlSampler, samplerIndex);
    }
}

void VulkanRHLGraphicsWorkContext::SetPipelineTexture(VulkanRHLTexture *rhlTexture, std::string_view resourceName) {
    VulkanGraphicsPipeline* gfxPipeline = m_pendingGFXState->GetGraphicsPipeline();
    assert(gfxPipeline);
    for (VulkanRHLShader* pipelineShader : gfxPipeline->GetShaderPipeline().GetShaderList()) {
        uint32_t textureIndex = pipelineShader->ResolveResourceIndex(resourceName);
        if (textureIndex != UINT32_MAX)
            SetTexture(pipelineShader, rhlTexture, textureIndex);
    }
}

void VulkanRHLGraphicsWorkContext::ApplyGlobalUniformBuffers(VulkanRHLShaderStage shaderStage, VulkanGraphicsPipeline *gfxPipeline) {
    VulkanRHLShader* rhlShader;
    if (!gfxPipeline->GetShaderPipeline().TryGetShader(shaderStage, rhlShader))
        return;

    for (uint32_t slotIndex = 0; slotIndex < rhlShader->GetGlobalSlotsCount(); slotIndex++) {
        VulkanShaderGlobalSlotEntry slotEntry = rhlShader->GetGlobalSlotEntry(slotIndex);
        SetUniformBuffer(rhlShader, GetGlobalUniformBuffer(slotEntry.m_slot), slotEntry.m_resourceIndex);
    }
}

vk::Rect2D VulkanRHLGraphicsWorkContext::RHLRectToVulkan(const VulkanRHLRect &rhlRect) {
    return vk::Rect2D(vk::Offset2D(static_cast<int32_t>(rhlRect.m_minX), static_cast<int32_t>(rhlRect.m_minY)),
        vk::Extent2D(rhlRect.m_maxX, rhlRect.m_maxY));
}
