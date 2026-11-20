#pragma once

#include "Proxy/RenderScene.h"
#include "Proxy/RenderView.h"

struct RenderSceneInput {
    RenderScene* m_scene;
    RenderViewport* m_viewport;
};