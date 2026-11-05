#pragma once

#include "IRenderer.h"
#include "Resources/ShaderUniformStruct.h"
#include <glm/glm.hpp>

class VulkanRHLRect;
class VulkanRHLUniformBuffer;

BEGIN_SHADER_UNIFORM_STRUCT(ViewUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, WorldToView)
    SHADER_UNIFORM_MEMBER(glm::mat4, ViewToClip)
    SHADER_UNIFORM_MEMBER(glm::mat4, WorldToClip)
    SHADER_UNIFORM_MEMBER(float, Time)
END_SHADER_UNIFORM_STRUCT()

BEGIN_SHADER_UNIFORM_STRUCT(ObjectUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, LocalToWorld)
END_SHADER_UNIFORM_STRUCT()

class ForwardRenderer : public IRenderer {
public:
    ~ForwardRenderer() override;
    ForwardRenderer();
    void Render(const RenderSceneInput& renderSceneInput, VulkanRHLCommandBuffer* rhlCommandBuffer) override;

private:
    VulkanRHLUniformBuffer* m_viewUniformBuffer = nullptr;
    VulkanRHLUniformBuffer* m_objectUniformBuffer = nullptr;
    static VulkanRHLRect RenderRectToRHL(const RenderRect& renderRect);
};
