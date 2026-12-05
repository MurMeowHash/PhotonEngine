#include "../Public/OpaqueGeometryPassRendering.h"
#include "VulkanRHLCommandBuffer.h"
#include "RenderSceneTargets.h"
#include "RenderingCommands/RenderGeometryProcessing.h"
#include "PassRenderingCommon.h"

void RenderPipeline::RecordOpaqueGeometryPass(VulkanRHLCommandBuffer *rhlCommandBuffer, const OpaqueGeometryPassInput &input) {
    for (const PhotonRenderView& renderView : input.m_renderViews) {
        rhlCommandBuffer->SetGlobalUniformBuffer(renderView.m_viewState->GetViewUniformDataBuffer());

        RHLPassBeginAttachmentInfo colorAttachment{RenderSceneTargetType::RST_Color, VulkanRHLAttachmentLoadOp::Clear};
        RHLPassBeginAttachmentInfo depthAttachment{RenderSceneTargetType::RST_Depth, VulkanRHLAttachmentLoadOp::Clear};
        BeginRasterPass(rhlCommandBuffer, input.m_renderSceneTargets, {&colorAttachment, 1},
            depthAttachment, renderView.m_viewRect);
        RenderCore::SubmitGeometryDrawCommandList(rhlCommandBuffer,{&renderView.m_geometryDrawLists[RenderGeometryPassType::GPT_Opaque]});
        EndRasterPass(rhlCommandBuffer);
    }
}
