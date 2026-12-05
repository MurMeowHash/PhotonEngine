#pragma once

#include <cstdint>
#include <chrono>
#include "Proxy/RenderObject.h"
#include "Proxy/RenderEnvironment.h"

class RenderScene;
class RenderMesh;
class RenderMaterial;
class RenderTexture;
class RenderObjectIdentifier;
class RenderViewState;
class GlobalShadersBlob;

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
    RenderMesh* m_dummyRenderMesh = nullptr;
    RenderTexture* m_dummyRenderTexture = nullptr;
    RenderMaterial* m_dummyRenderMaterial = nullptr;
    RenderObjectIdentifier m_dummyObjectIdentifier = RenderObjectIdentifier::Invalid();
    RenderTexture* m_dummySkyboxTexture = nullptr;
    RenderEnvironmentIdentifier m_dummyEnvironmentIdentifier = RenderEnvironmentIdentifier(Photon::Result::UnknownFailure);
    RenderViewState* m_viewportViewState = nullptr;
    GlobalShadersBlob* m_globalShadersBlob = nullptr;
    std::chrono::steady_clock::time_point m_startTime = std::chrono::steady_clock::now();

    void CreateDummyRenderScene();
    void CreateDummyRenderEnvironment();
};