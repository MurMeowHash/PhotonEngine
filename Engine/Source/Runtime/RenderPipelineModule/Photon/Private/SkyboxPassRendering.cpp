#include "../Public/SkyboxPassRendering.h"
#include "VulkanRHLCommandBuffer.h"
#include "PassRenderingCommon.h"
#include "ScreenPassRendering.h"
#include "RenderCoreCommon.h"

IMPLEMENT_GLOBAL_SHADER(SkyboxPassFS, "Private/SkyboxPass.hlsl", "SkyboxPassFS", VulkanRHLShaderStage::Fragment)

void RenderPipeline::RecordSkyboxPass(VulkanRHLCommandBuffer *rhlCommandBuffer, const SkyboxPassInput &input) {
    VulkanDynamicRHL* dynamicRHL = GET_DYNAMIC_RHL();
    for (const PhotonRenderView& renderView : input.m_renderViews) {
        rhlCommandBuffer->SetGlobalUniformBuffer(renderView.m_viewState->GetViewUniformDataBuffer());

        RHLPassBeginAttachmentInfo colorAttachment{RenderSceneTargetType::RST_Color, VulkanRHLAttachmentLoadOp::Load};
        RHLPassBeginAttachmentInfo depthAttachment{RenderSceneTargetType::RST_Depth, VulkanRHLAttachmentLoadOp::Load};
        BeginRasterPass(rhlCommandBuffer, input.m_renderSceneTargets, {&colorAttachment, 1},
            depthAttachment, renderView.m_viewRect);
        VulkanRHLRasterDescriptor skyboxRasterDescriptor{};
        skyboxRasterDescriptor
            .AddVertexStage(VulkanRHLVertexShadingStage()
                .SetVertexShader(input.m_globalShadersBlob->Resolve<ScreenPassVS>())
                .SetVertexLayout(dynamicRHL->PoolRHLVertexLayout({})))
            .AddPrimitiveAssemblyStage(VulkanRHLPrimitiveAssemblyStage()
                .SetPrimitiveType(Photon::Vulkan::RHLPrimitiveType::Triangle))
            .AddFragmentStage(VulkanRHLFragmentShadingStage()
                .SetFragmentShader(input.m_globalShadersBlob->Resolve<SkyboxPassFS>()));
        rhlCommandBuffer->BindPipeline(skyboxRasterDescriptor);
        rhlCommandBuffer->DrawPrimitive(3);
        EndRasterPass(rhlCommandBuffer);
    }
}
