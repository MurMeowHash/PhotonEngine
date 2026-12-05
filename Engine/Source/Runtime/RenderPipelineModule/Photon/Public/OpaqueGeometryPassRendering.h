#pragma once

#include "PassRenderingCommon.h"
#include "PhotonRenderPrimitives.h"
#include <span>

class VulkanRHLCommandBuffer;
class RenderSceneTargets;
class RenderScene;
class VulkanRHLUniformBuffer;
class RenderGeometryDrawCommandList;

struct OpaqueGeometryPassInput {
    std::span<const PhotonRenderView> m_renderViews;
    RenderSceneTargets* m_renderSceneTargets;
};

namespace RenderPipeline::Photon {
    void RecordOpaqueGeometryPass(VulkanRHLCommandBuffer* rhlCommandBuffer, const OpaqueGeometryPassInput& input);
}