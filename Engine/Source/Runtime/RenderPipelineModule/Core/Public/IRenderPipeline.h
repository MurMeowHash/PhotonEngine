#pragma once

#include "RenderSceneInput.h"

class VulkanRHLCommandBuffer;

class IRenderPipeline {
public:
    virtual ~IRenderPipeline() = default;
    virtual void Render(VulkanRHLCommandBuffer* rhlCommandBuffer, const RenderSceneInput& input) = 0;
};
