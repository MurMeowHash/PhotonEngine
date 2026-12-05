#pragma once

#include <glm/glm.hpp>
#include "RenderTarget.h"
#include <vector>
#include "Resources/ShaderUniformStruct.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanGlobals.h"
#include "Rect.h"
#include <span>

class VulkanRHLUniformBuffer;

BEGIN_SHADER_UNIFORM_STRUCT(ViewUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, worldToView)
    SHADER_UNIFORM_MEMBER(glm::mat4, viewToClip)
    SHADER_UNIFORM_MEMBER(glm::mat4, worldToClip)
    SHADER_UNIFORM_MEMBER(glm::mat4, clipToWorld)
    SHADER_UNIFORM_MEMBER(glm::vec3, worldCameraOrigin)
END_SHADER_UNIFORM_STRUCT()

struct RenderViewStateCreateInfo {

};

class RenderViewState {
public:
    ~RenderViewState();
    static RenderViewState* Create(MOCK_CREATE_INFO const RenderViewStateCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] VulkanRHLUniformBuffer* GetViewUniformDataBuffer() const {
        return m_viewUniformDataBuffer;
    }
private:
    VulkanRHLUniformBuffer* m_viewUniformDataBuffer = nullptr;
};

struct RenderViewMatrices {
    glm::mat4 m_worldToViewMatrix;
    glm::mat4 m_viewToClipMatrix;
    glm::mat4 m_worldToClipMatrix;
    glm::mat4 m_clipToWorldMatrix;
};

struct RenderView {
    UInt32Rect m_viewRect;
    RenderViewMatrices m_viewMatrices;
    glm::vec3 m_viewOrigin;
    RenderViewState* m_viewState;
};

struct RenderViewport {
    RenderTarget* m_renderTarget;
    std::span<const RenderView> m_views;
};

namespace RenderCore {
    inline void FillRenderViewUniformData(const RenderView& renderView, ViewUniformData& viewUniformData) {
        viewUniformData.worldToView = renderView.m_viewMatrices.m_worldToViewMatrix;
        viewUniformData.viewToClip = renderView.m_viewMatrices.m_viewToClipMatrix;
        viewUniformData.worldToClip = renderView.m_viewMatrices.m_worldToClipMatrix;
        viewUniformData.clipToWorld = renderView.m_viewMatrices.m_clipToWorldMatrix;
        viewUniformData.worldCameraOrigin = renderView.m_viewOrigin;
    }
}
