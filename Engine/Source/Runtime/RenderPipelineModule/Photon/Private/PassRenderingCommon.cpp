#include "../Public/PassRenderingCommon.h"
#include "VulkanRHLCommandBuffer.h"

void RenderPipeline::Photon::BeginRasterPass(VulkanRHLCommandBuffer* rhlCommandBuffer, RenderSceneTargets* renderSceneTargets,
        std::span<const RHLPassBeginAttachmentInfo> colorAttachments, const std::optional<RHLPassBeginAttachmentInfo>& depthAttachment,
        UInt32Rect viewRect) {
    std::vector<VulkanRHLRenderPassAttachmentInput> passColorAttachments{};
    passColorAttachments.reserve(colorAttachments.size());

    for (const RHLPassBeginAttachmentInfo& colorAttachment : colorAttachments) {
        VulkanRHLTexture* colorTargetTexture = renderSceneTargets->GetRenderSceneTarget(colorAttachment.m_rstType);
        rhlCommandBuffer->Transition({colorTargetTexture,
            VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::AutoUniform,
            VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::RenderTarget}
            );
        passColorAttachments.emplace_back(colorTargetTexture,
            renderSceneTargets->GetTargetClearValue(colorAttachment.m_rstType), colorAttachment.m_loadOp);
    }

    std::optional<VulkanRHLRenderPassAttachmentInput> passDepthAttachment{};
    if (depthAttachment.has_value()) {
        VulkanRHLTexture* depthTargetTexture = renderSceneTargets->GetRenderSceneTarget(depthAttachment->m_rstType);
        rhlCommandBuffer->Transition({depthTargetTexture,
            VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::AutoUniform,
            VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::DepthTarget}
            );

        passDepthAttachment = VulkanRHLRenderPassAttachmentInput(
            depthTargetTexture,
            renderSceneTargets->GetTargetClearValue(depthAttachment->m_rstType),
            depthAttachment->m_loadOp
            );
    }

    VulkanRHLRenderPassBeginInfo passBeginInfo{
        passColorAttachments,
        passDepthAttachment,
        viewRect
    };

    rhlCommandBuffer->BeginRenderPass(passBeginInfo);
    rhlCommandBuffer->SetViewport(
        VulkanRHLViewportBounds{static_cast<float>(viewRect.m_minX), static_cast<float>(viewRect.m_minY), 0.0f,
            static_cast<float>(viewRect.m_maxX), static_cast<float>(viewRect.m_maxY), 1.0f});
    rhlCommandBuffer->SetScissor(viewRect);
}

void RenderPipeline::Photon::EndRasterPass(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    rhlCommandBuffer->EndRenderPass();
}
