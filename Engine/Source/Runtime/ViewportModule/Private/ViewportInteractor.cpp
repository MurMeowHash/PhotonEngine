#include "../Public/ViewportInteractor.h"
#include "ModuleGlobals.h"
#include "Viewport.h"
#include "VulkanRHLCommandBufferImmediate.h"
#include "VulkanRHLModule.h"
#include "Shaders/UnlitShader.h"
#include "Shaders/Shader.h"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb/stb_image.h>
#include "PlatformInteractor.h"
#include <algorithm>
#include <cstring>
#include <cassert>
#include <array>
#include "Proxy/RenderScene.h"
#include "Proxy/RenderShaderResource.h"
#include "PhotonRenderPipeline.h"
#include "Proxy/RenderView.h"
#include "BackroomsScene.h"

using Photon::Module::g_activeModuleSequence;

ViewportInteractor::~ViewportInteractor() {
    delete m_viewportViewState;
    delete m_backroomsScene;
    m_dummyRenderScene->DestroyRenderEnvironment(m_dummyEnvironmentIdentifier);
    delete m_dummySkyboxTexture;
    delete m_dummyRenderScene;
}

ViewportInteractor::ViewportInteractor() {
    m_globalShadersBlob = g_activeModuleSequence->ResolveModule<VulkanRHLModule>()->GetGlobalShadersBlob();
    CreateDummyRenderScene();
    m_backroomsScene = new BackroomsScene(m_dummyRenderScene, m_globalShadersBlob);
}

void ViewportInteractor::ConnectViewport(Viewport *viewport) {
    m_viewport = viewport;
}

void ViewportInteractor::DrawViewport(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) const {
    bool canRender = m_viewport->BeginRendering(rhlCommandBuffer);
    if (!canRender)
        return;

    m_debugFlyCamera.Update();
    const glm::vec3 cameraPosition = m_debugFlyCamera.GetPosition();
    glm::mat4 worldToViewMatrix = m_debugFlyCamera.GetWorldToViewMatrix();
    glm::mat4 viewToClipMatrix = glm::perspective(glm::radians(60.0f),
        static_cast<float>(m_viewport->GetWidth()) / m_viewport->GetHeight(), 0.1f, 100.0f);
    viewToClipMatrix[1][1] *= -1.0f;
    glm::mat4 worldToClipMatrix = viewToClipMatrix * worldToViewMatrix;
    glm::mat4 clipToWorldMatrix = glm::inverse(worldToClipMatrix);

    IRenderPipeline* renderPipeline = new PhotonRenderPipeline();
    RenderViewport renderViewport{};
    renderViewport.m_renderTarget = m_viewport;
    RenderViewMatrices renderViewMatrices {
        worldToViewMatrix,
        viewToClipMatrix,
        worldToClipMatrix,
        clipToWorldMatrix
    };
    RenderView renderView{
        UInt32Rect(0, 0, m_viewport->GetWidth(), m_viewport->GetHeight()),
        renderViewMatrices,
        cameraPosition,
        m_viewportViewState
    };
    renderViewport.m_views = {&renderView, 1};
    RenderSceneInput renderSceneInput{
        m_dummyRenderScene,
        &renderViewport,
        m_globalShadersBlob
    };
    renderPipeline->Render(rhlCommandBuffer, renderSceneInput);
    delete renderPipeline;
    m_viewport->EndRendering(rhlCommandBuffer);
}

void ViewportInteractor::ChangeViewportSize(uint32_t windowWidth, uint32_t windowHeight) {
    m_viewport->ChangeSize(windowWidth, windowHeight);
}

void ViewportInteractor::CreateDummyRenderEnvironment() {
    const std::array<const char*, 6> skyboxFaceNames = {"px.png", "nx.png", "py.png", "ny.png", "pz.png", "nz.png"};
    std::array<stbi_uc*, 6> skyboxFacePixels{};
    std::array<RenderTextureSubresource, 6> skyboxFaceSubresources{};
    int skyboxFaceResX = 0, skyboxFaceResY = 0;

    for (uint32_t faceIndex = 0u; faceIndex < skyboxFaceNames.size(); faceIndex++) {
        const std::filesystem::path facePath = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/EngineResources" / skyboxFaceNames[faceIndex];
        int faceResX, faceResY, faceChannelsCount;
        skyboxFacePixels[faceIndex] = stbi_load(facePath.string().c_str(), &faceResX, &faceResY, &faceChannelsCount, STBI_rgb_alpha);
        assert(skyboxFacePixels[faceIndex] != nullptr);
        if (faceIndex == 0u) {
            skyboxFaceResX = faceResX;
            skyboxFaceResY = faceResY;
        }
        assert(faceResX == skyboxFaceResX && faceResY == skyboxFaceResY && faceResX == faceResY);

        const size_t faceSize = static_cast<size_t>(faceResX) * static_cast<size_t>(faceResY) * 4ull;
        skyboxFaceSubresources[faceIndex] = RenderTextureSubresource{
            std::as_bytes(std::span(skyboxFacePixels[faceIndex], faceSize)), 0u, faceIndex};
    }

    RenderTextureDescription skyboxTextureDescription{
        RenderTextureShape::T_Cube,
        RenderTextureSourceFormat::R8G8B8A8,
        glm::u32vec2(skyboxFaceResX, skyboxFaceResY),
        1,
        1,
        6,
        true,
        skyboxFaceSubresources
    };
    RenderTextureBakeDataCreateInfo skyboxTextureBakeDataCreateInfo{&skyboxTextureDescription};
    RenderTextureBakeData skyboxTextureBakeData(skyboxTextureBakeDataCreateInfo);
    for (stbi_uc* facePixels : skyboxFacePixels)
        stbi_image_free(facePixels);

    RenderBakedTextureCreateInfo skyboxBakedTextureCreateInfo{
        &skyboxTextureBakeData,
        RenderTextureSampleDescription(
            RenderTextureSampleFilter::Bilinear,
            RenderTextureSampleAddressMode::ClampToEdge,
            RenderTextureSampleAddressMode::ClampToEdge,
            RenderTextureSampleAddressMode::ClampToEdge
            )
    };
    m_dummySkyboxTexture = RenderBakedTexture::Create(skyboxBakedTextureCreateInfo);

    RenderEnvironmentCreateInfo environmentCreateInfo{m_dummySkyboxTexture};
    m_dummyEnvironmentIdentifier = m_dummyRenderScene->CreateRenderEnvironment(environmentCreateInfo);
}

void ViewportInteractor::CreateDummyRenderScene() {
    m_dummyRenderScene = RenderScene::Create({});
    CreateDummyRenderEnvironment();
    m_viewportViewState = RenderViewState::Create({});
}