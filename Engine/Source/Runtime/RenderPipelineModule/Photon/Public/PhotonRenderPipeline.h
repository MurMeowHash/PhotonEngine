#pragma once

#include "IRenderPipeline.h"
#include "PhotonRenderPrimitives.h"

class RenderScene;

namespace RenderPipeline::Photon {
    [[nodiscard]] inline RenderGeometrySortFilter GetPassSortFilter(RenderGeometryPassType passType) {
        switch (passType) {
            case RenderGeometryPassType::GPT_Opaque:
                return RenderGeometrySortFilter::ByPipeline;
            default:
                assert(false);
                return RenderGeometrySortFilter::None;
        }
    }
}

class PhotonRenderPipeline : public IRenderPipeline {
public:
    void Render(VulkanRHLCommandBuffer *rhlCommandBuffer, const RenderSceneInput &input) override;

private:
    [[nodiscard]] static std::vector<PhotonRenderView> PrepareRenderViews(VulkanRHLCommandBuffer *rhlCommandBuffer,
        RenderScene* renderScene, std::span<const RenderView> clientViews);
    static void BuildViewDrawLists(PhotonRenderView& renderView, RenderScene* renderScene);
};
