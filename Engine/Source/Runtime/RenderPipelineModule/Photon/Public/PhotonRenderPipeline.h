#pragma once

#include "IRenderPipeline.h"

class PhotonRenderPipeline : public IRenderPipeline {
public:
    void Render(VulkanRHLCommandBuffer *rhlCommandBuffer, const RenderSceneInput &input) override;
};
