#pragma once

#include "IRenderer.h"
#include "Resources/ShaderUniformStruct.h"
#include <glm/glm.hpp>

struct VulkanRHLRect;
class VulkanRHLUniformBuffer;
class VulkanRHLTexture;
class VulkanDynamicRHL;
class VulkanRHLSampler;

BEGIN_SHADER_UNIFORM_STRUCT(ViewUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, worldToView)
    SHADER_UNIFORM_MEMBER(glm::mat4, viewToClip)
    SHADER_UNIFORM_MEMBER(glm::mat4, worldToClip)
    SHADER_UNIFORM_MEMBER(glm::mat4, clipToWorld)
    SHADER_UNIFORM_MEMBER(glm::vec3, worldCameraOrigin)
    SHADER_UNIFORM_MEMBER(float, time)
    BEGIN_SHADER_UNIFORM_RESOURCES()
        SHADER_UNIFORM_SAMPLER(sharedBilinearClampedSampler)
    END_SHADER_UNIFORM_RESOURCES()
END_SHADER_UNIFORM_STRUCT()

BEGIN_SHADER_UNIFORM_STRUCT(EnvironmentUniformData)
    BEGIN_SHADER_UNIFORM_RESOURCES()
        SHADER_UNIFORM_TEXTURE(skyboxTexture)
    END_SHADER_UNIFORM_RESOURCES()
END_SHADER_UNIFORM_STRUCT()

BEGIN_SHADER_UNIFORM_STRUCT(ObjectUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, localToWorld)
END_SHADER_UNIFORM_STRUCT()

class ForwardRenderer : public IRenderer {
public:
    ~ForwardRenderer() override;
    ForwardRenderer();
    void Render(const RenderSceneInput& renderSceneInput, VulkanRHLCommandBuffer* rhlCommandBuffer) override;

private:
    VulkanRHLUniformBuffer* m_viewUniformBuffer = nullptr;
    VulkanRHLUniformBuffer* m_environmentUniformBuffer = nullptr;
    VulkanRHLUniformBuffer* m_objectUniformBuffer = nullptr;
    VulkanDynamicRHL* m_vulkanDynamicRHL = nullptr;

    VulkanRHLTexture* m_depthTexture = nullptr;

    uint32_t m_prevRenderWidth{};
    uint32_t m_prevRenderHeight{};

    VulkanRHLSampler* m_sharedBilinearClampedSampler = nullptr;

    static VulkanRHLRect RenderRectToRHL(const RenderRect& renderRect);
    void CreateDepthTexture(VulkanRHLCommandBuffer* rhlCommandBuffer, uint32_t width, uint32_t height);
};
