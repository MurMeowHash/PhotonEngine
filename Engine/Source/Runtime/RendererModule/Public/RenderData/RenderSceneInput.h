#pragma once

#include "RenderTarget.h"
#include <cstdint>
#include <glm/glm.hpp>

class VulkanRHLVertexShader;
class VulkanRHLFragmentShader;
class VulkanRHLVertexInput;
class VulkanRHLBuffer;
class VulkanRHLTexture;
class VulkanRHLSampler;

namespace Photon::Vulkan {
    enum class RHLPrimitiveType;
}

struct RenderRect {
    float m_xMin;
    float m_xMax;
    float m_yMin;
    float m_yMax;
};

struct RenderView {
    RenderRect m_renderRect;
    glm::mat4 m_worldToViewMatrix;
    glm::mat4 m_viewToClipMatrix;
    glm::vec3 m_worldCameraOrigin;
    float m_time;
};

struct RenderViewCollection {
    RenderView m_renderView;
};

struct RenderObject {
    VulkanRHLVertexInput* m_vertexInput;
    VulkanRHLBuffer* m_indexBuffer;
    uint32_t m_indexCount;
    VulkanRHLVertexShader* m_vertexShader;
    VulkanRHLFragmentShader* m_fragmentShader;
    glm::mat4 m_localToWorldMatrix;
    Photon::Vulkan::RHLPrimitiveType m_primitiveType;
    VulkanRHLTexture* m_baseColorTexture;
    VulkanRHLSampler* m_baseColorSampler;
};

struct RenderScene {
    RenderObject m_renderObject;
    VulkanRHLTexture* m_skyboxTexture;
};

struct RenderSceneInput {
    RenderTarget* m_renderTarget;
    RenderViewCollection m_renderViewCollection;
    RenderScene m_renderScene;
};
