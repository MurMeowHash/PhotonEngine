#pragma once

#include <array>
#include <cstdint>
#include "Proxy/RenderObject.h"
#include "DebugSplitScreen.h"
#include "Proxy/RenderEnvironment.h"

class RenderScene;
class RenderMesh;
class RenderMaterial;
class RenderTexture;
class RenderObjectIdentifier;
class RenderViewState;
class GlobalShadersBlob;
class BackroomsScene;

class Viewport;
class VulkanRHLCommandBufferImmediate;

class ViewportInteractor {
public:
    ~ViewportInteractor();
    explicit ViewportInteractor();
    void ConnectViewport(Viewport* viewport);
    void DrawViewport(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) const;
    void ChangeViewportSize(uint32_t windowWidth, uint32_t windowHeight);
private:
    Viewport* m_viewport = nullptr;
    RenderScene* m_dummyRenderScene = nullptr;
    RenderTexture* m_dummySkyboxTexture = nullptr;
    RenderEnvironmentIdentifier m_dummyEnvironmentIdentifier = RenderEnvironmentIdentifier(Photon::Result::UnknownFailure);
    std::array<RenderViewState*, DebugSplitScreen::k_maxViewsCount> m_viewportViewStates{};
    GlobalShadersBlob* m_globalShadersBlob = nullptr;
    BackroomsScene* m_backroomsScene = nullptr;
    mutable DebugSplitScreen m_debugSplitScreen{glm::vec3(0.0f, 1.0f, 3.6f), 3.14159265f, -0.165f};

    void CreateDummyRenderScene();
    void CreateDummyRenderEnvironment();
};