#include "../Public/PhotonRenderPipeline.h"
#include "VulkanRHLCommandBuffer.h"
#include "Proxy/RenderView.h"
#include "RenderSceneTargets.h"
#include "OpaqueGeometryPassRendering.h"
#include "RenderingCommands/RenderGeometryProcessing.h"
#include "SkyboxPassRendering.h"

void PhotonRenderPipeline::Render(VulkanRHLCommandBuffer *rhlCommandBuffer, const RenderSceneInput &input) {
    RenderScene* renderScene = input.m_scene;

    renderScene->Commit(rhlCommandBuffer);
    rhlCommandBuffer->SetGlobalUniformBuffer(renderScene->GetSceneUniformDataBuffer());

    VulkanRHLTexture* renderTargetRHLTexture = input.m_viewport->m_renderTarget->GetVulkanRHLTexture();
    RenderSceneTargetsCreateInfo rstCreateInfo{};
    rstCreateInfo.m_extent = renderTargetRHLTexture->GetExtent();
    rstCreateInfo.AddExternalTarget(RenderSceneTargetType::RST_Color, renderTargetRHLTexture);
    RenderSceneTargets renderSceneTargets = RenderSceneTargets(rstCreateInfo);

    std::vector<PhotonRenderView> renderViews = PrepareRenderViews(rhlCommandBuffer, renderScene, input.m_viewport->m_views);
    OpaqueGeometryPassInput opaqueGeometryPassInput{
        renderViews,
        &renderSceneTargets,
    };
    RenderPipeline::RecordOpaqueGeometryPass(rhlCommandBuffer, opaqueGeometryPassInput);

    SkyboxPassInput skyboxPassInput{
        renderViews,
        &renderSceneTargets,
        input.m_globalShadersBlob
    };
    RenderPipeline::RecordSkyboxPass(rhlCommandBuffer, skyboxPassInput);
}

std::vector<PhotonRenderView> PhotonRenderPipeline::PrepareRenderViews(VulkanRHLCommandBuffer *rhlCommandBuffer,
        RenderScene* renderScene, std::span<const RenderView> clientViews) {
    std::vector<PhotonRenderView> photonRenderViews{};
    photonRenderViews.reserve(clientViews.size());

    for (const RenderView& clientView : clientViews) {
        PhotonRenderView photonRenderView(clientView);
        assert(photonRenderView.m_viewState != nullptr);
        ViewUniformData viewUniformData{};
        RenderCore::FillRenderViewUniformData(clientView, viewUniformData);
        rhlCommandBuffer->WriteUniformBuffer(photonRenderView.m_viewState->GetViewUniformDataBuffer(), &viewUniformData);

        BuildViewDrawLists(photonRenderView, renderScene);
        photonRenderViews.emplace_back(std::move(photonRenderView));
    }

    return photonRenderViews;
}

void PhotonRenderPipeline::BuildViewDrawLists(PhotonRenderView& renderView, RenderScene* renderScene) {
    for (uint32_t geometryPass = 0u; geometryPass < RenderGeometryPassType::GPT_Count; geometryPass++) {
        RenderGeometryPassType geometryPassType = static_cast<RenderGeometryPassType>(geometryPass);

        RenderGeometryDrawCommandListBuildInfo drawCommandListBuildInfo {
            renderScene,
            RenderPipeline::Photon::GetPassSortFilter(geometryPassType),
            geometryPassType
        };

        renderView.m_geometryDrawLists[geometryPass].Begin(drawCommandListBuildInfo);
    }

    const uint32_t objectsCount = renderScene->GetObjectsCount();
    for (uint32_t objectIndex = 0u; objectIndex < objectsCount; ++objectIndex) {
        const RenderObject& sceneObject = renderScene->GetRenderObject(objectIndex);
        for (RenderGeometryDrawCommandList& drawList : renderView.m_geometryDrawLists)
            drawList.AddDrawCommand(sceneObject, objectIndex);
    }

    for (RenderGeometryDrawCommandList& drawList : renderView.m_geometryDrawLists)
        drawList.End();
}
