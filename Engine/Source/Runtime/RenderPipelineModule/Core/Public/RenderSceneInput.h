#pragma once

#include "Proxy/RenderScene.h"
#include "Proxy/RenderView.h"
#include "Shaders/Shader.h"

struct RenderSceneInput {
    RenderScene* m_scene;
    RenderViewport* m_viewport;
    GlobalShadersBlob* m_globalShadersBlob;
};