#pragma once

#include "PhotonRenderPrimitives.h"
#include <span>

class VulkanRHLCommandBuffer;
class RenderSceneTargets;

struct OpaqueGeometryPassInput {
    std::span<const PhotonRenderView> m_renderViews;
    RenderSceneTargets* m_renderSceneTargets;
};

namespace RenderPipeline {
    void RecordOpaqueGeometryPass(VulkanRHLCommandBuffer* rhlCommandBuffer, const OpaqueGeometryPassInput& input);
}