#pragma once

#include <glm/glm.hpp>
#include "RenderTarget.h"
#include <vector>

struct RenderRect {
    uint32_t m_minX;
    uint32_t m_minY;
    uint32_t m_maxX;
    uint32_t m_maxY;
};

struct RenderViewMatrices {
    glm::mat4 m_worldToViewMatrix;
    glm::mat4 m_viewToClipMatrix;
    glm::mat4 m_worldToClipMatrix;
    glm::mat4 m_clipToWorldMatrix;
};

struct RenderView {
    RenderRect m_viewRect;
    RenderViewMatrices m_viewMatrices;
    glm::vec3 m_viewOrigin;
};

struct RenderViewport {
    RenderTarget* m_renderTarget;
    std::vector<RenderView> m_views;
};
