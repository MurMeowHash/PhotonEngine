#pragma once
#include "IRenderer.h"

class VulkanRHLRect;
class VulkanRHLUniformBuffer;

class ForwardRenderer : public IRenderer {
public:
    ~ForwardRenderer() override;
    ForwardRenderer();
    void Render(const RenderSceneInput& renderSceneInput, VulkanRHLCommandBuffer* rhlCommandBuffer) override;

private:
    VulkanRHLUniformBuffer* m_perDrawUniformBuffer = nullptr;

    static VulkanRHLRect RenderRectToRHL(const RenderRect& renderRect);
};
