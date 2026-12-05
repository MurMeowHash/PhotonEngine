#pragma once

#include "PhotonRenderPrimitives.h"
#include <span>
#include "Shaders/Shader.h"

class VulkanRHLCommandBuffer;
class RenderSceneTargets;
class RenderScene;
class GlobalShadersBlob;

class SkyboxPassFS : public Shader<VulkanRHLFragmentShader> {
    DECLARE_GLOBAL_SHADER()
};

struct SkyboxPassInput {
    std::span<const PhotonRenderView> m_renderViews;
    RenderSceneTargets* m_renderSceneTargets;
    GlobalShadersBlob* m_globalShadersBlob;
};

namespace RenderPipeline {
    void RecordSkyboxPass(VulkanRHLCommandBuffer* rhlCommandBuffer, const SkyboxPassInput& input);
}