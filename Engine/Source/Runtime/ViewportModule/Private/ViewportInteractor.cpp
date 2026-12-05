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

using Photon::Module::g_activeModuleSequence;

ViewportInteractor::~ViewportInteractor() {
    delete m_viewportViewState;
    m_dummyRenderScene->RemoveRenderObject(m_dummyObjectIdentifier);
    delete m_dummyRenderMaterial;
    delete m_dummyRenderTexture;
    delete m_dummyRenderMesh;
    m_dummyRenderScene->DestroyRenderEnvironment(m_dummyEnvironmentIdentifier);
    delete m_dummySkyboxTexture;
    delete m_dummyRenderScene;
}

ViewportInteractor::ViewportInteractor() {
    m_globalShadersBlob = g_activeModuleSequence->ResolveModule<VulkanRHLModule>()->GetGlobalShadersBlob();
    CreateDummyRenderScene();
}

void ViewportInteractor::ConnectViewport(Viewport *viewport) {
    m_viewport = viewport;
}

void ViewportInteractor::DrawViewport(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) const {
    bool canRender = m_viewport->BeginRendering(rhlCommandBuffer);
    if (!canRender)
        return;

    const float elapsedTime = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_startTime).count();
    const float cameraOrbitAngle = elapsedTime * 0.5f;
    const float cameraOrbitRadius = 3.6f;
    glm::vec3 cameraPosition(cameraOrbitRadius * glm::sin(cameraOrbitAngle), 1.0f, cameraOrbitRadius * glm::cos(cameraOrbitAngle));
    glm::vec3 target(0.0f, 0.4f, 0.0f);
    glm::vec3 up(0.0f, 1.0f, 0.0f);
    glm::mat4 worldToViewMatrix = glm::lookAt(cameraPosition, target, up);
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

    std::array<glm::vec3, 24> dummyVertices = {
        glm::vec3(-0.5f, 0.5f, 0.5f),
        glm::vec3(0.5f, 0.5f, 0.5f),
        glm::vec3(0.5f, -0.5f, 0.5f),
        glm::vec3(-0.5f, -0.5f, 0.5f),

        glm::vec3(0.5f, 0.5f, -0.5f),
        glm::vec3(-0.5f, 0.5f, -0.5f),
        glm::vec3(-0.5f, -0.5f, -0.5f),
        glm::vec3(0.5f, -0.5f, -0.5f),

        glm::vec3(-0.5f, 0.5f, -0.5f),
        glm::vec3(-0.5f, 0.5f, 0.5f),
        glm::vec3(-0.5f, -0.5f, 0.5f),
        glm::vec3(-0.5f, -0.5f, -0.5f),

        glm::vec3(0.5f, 0.5f, 0.5f),
        glm::vec3(0.5f, 0.5f, -0.5f),
        glm::vec3(0.5f, -0.5f, -0.5f),
        glm::vec3(0.5f, -0.5f, 0.5f),

        glm::vec3(-0.5f, 0.5f, -0.5f),
        glm::vec3(0.5f, 0.5f, -0.5f),
        glm::vec3(0.5f, 0.5f, 0.5f),
        glm::vec3(-0.5f, 0.5f, 0.5f),

        glm::vec3(-0.5f, -0.5f, 0.5f),
        glm::vec3(0.5f, -0.5f, 0.5f),
        glm::vec3(0.5f, -0.5f, -0.5f),
        glm::vec3(-0.5f, -0.5f, -0.5f)
    };

    std::array<glm::vec2, 24> dummyUVs = {
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f),
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f),
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f),
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f),
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f),
        glm::vec2(0.0f, 0.0f), glm::vec2(1.0f, 0.0f), glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 1.0f)
    };

    std::array<glm::u8vec4, 24> dummyColors = {
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(77, 77, 204, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(179, 77, 77, 255),

        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(26, 77, 77, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(77, 128, 77, 255),

        glm::u8vec4(26, 77, 77, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(179, 77, 77, 255),
        glm::u8vec4(77, 77, 77, 255),

        glm::u8vec4(77, 77, 204, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(77, 128, 77, 255),
        glm::u8vec4(77, 77, 77, 255),

        glm::u8vec4(26, 77, 77, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(77, 77, 204, 255),
        glm::u8vec4(77, 77, 77, 255),

        glm::u8vec4(179, 77, 77, 255),
        glm::u8vec4(77, 77, 77, 255),
        glm::u8vec4(77, 128, 77, 255),
        glm::u8vec4(77, 77, 77, 255)
    };

    std::array<uint16_t, 36> dummyIndices = {
        0, 1, 2, 0, 2, 3,
        4, 5, 6, 4, 6, 7,
        8, 9, 10, 8, 10, 11,
        12, 13, 14, 12, 14, 15,
        16, 17, 18, 16, 18, 19,
        20, 21, 22, 20, 22, 23
    };

    RenderMeshDescription dummyMeshDescription{};
    dummyMeshDescription.SetMeshChannelData(RenderMeshChannelType::RMC_Positions, RenderMeshChannelInput<glm::vec3>{dummyVertices});
    dummyMeshDescription.SetMeshChannelData(RenderMeshChannelType::RMC_TexCoords, RenderMeshChannelInput<glm::vec2>{dummyUVs});
    dummyMeshDescription.SetMeshChannelData(RenderMeshChannelType::RMC_Colors, RenderMeshChannelInput<glm::u8vec4>(dummyColors));
    dummyMeshDescription.SetMeshIndices(dummyIndices);

    RenderMeshBakeDataCreateInfo dummyMeshBakeDataCreateInfo{&dummyMeshDescription};
    RenderMeshBakeData dummyMeshBakeData(dummyMeshBakeDataCreateInfo);
    RenderMeshCreateInfo dummyMeshCreateInfo{&dummyMeshBakeData};
    m_dummyRenderMesh = RenderMesh::Create(dummyMeshCreateInfo);

    RenderTransform dummyObjectTransform(glm::mat4(1.0f));

    const std::filesystem::path containerPath = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/EngineResources/container.jpg";
    int containerResX, containerResY, containerChannelsCount;
    stbi_uc* containerPixels = stbi_load(containerPath.string().c_str(), &containerResX, &containerResY,
        &containerChannelsCount, STBI_rgb_alpha);

    const size_t containerSize = static_cast<size_t>(containerResX) * static_cast<size_t>(containerResY) * 4ull;
    std::span<std::byte> containerBytes = std::as_writable_bytes(std::span(containerPixels, containerSize));

    RenderTextureSubresource dummyTextureSubresource{containerBytes, 0, 0};
    RenderTextureDescription dummyTextureDescription{
        RenderTextureShape::T_2D,
        RenderTextureSourceFormat::R8G8B8A8,
        glm::u32vec2(containerResX, containerResY),
        1,
        1,
        1,
        true,
        {&dummyTextureSubresource, 1}
    };
    RenderTextureBakeDataCreateInfo dummyTextureBakeDataCreateInfo{&dummyTextureDescription};
    RenderTextureBakeData dummyTextureBakeData(dummyTextureBakeDataCreateInfo);
    std::free(containerPixels);
    RenderBakedTextureCreateInfo dummyBakedTextureCreateInfo{
        &dummyTextureBakeData,
        RenderTextureSampleDescription(
            RenderTextureSampleFilter::Trilinear,
            RenderTextureSampleAddressMode::Repeat,
            RenderTextureSampleAddressMode::Repeat,
            RenderTextureSampleAddressMode::Repeat
            )
    };
    m_dummyRenderTexture = RenderBakedTexture::Create(dummyBakedTextureCreateInfo);

    const VulkanRHLUniformBufferLayout* unlitMaterialLayout = UnlitMaterial::GetBufferLayout();
    RenderMaterialCreateInfo dummyMaterialCreateInfo{};
    RenderMaterialPassShaders dummyOpaqueMaterialPassShaders(m_globalShadersBlob->Resolve<UnlitVS>(), m_globalShadersBlob->Resolve<UnlitFS>());
    dummyMaterialCreateInfo.AddPassShaders(RenderGeometryPassType::GPT_Opaque, dummyOpaqueMaterialPassShaders);
    dummyMaterialCreateInfo.m_materialLayout = unlitMaterialLayout;
    m_dummyRenderMaterial = RenderMaterial::Create(dummyMaterialCreateInfo);

    uint32_t baseColorTextureIndex = unlitMaterialLayout->FindResourceIndex("baseColorTexture");
    m_dummyRenderMaterial->SetParameter(baseColorTextureIndex, m_dummyRenderTexture);

    RenderObjectCreateInfo dummyObjectCreateInfo{m_dummyRenderMesh, m_dummyRenderMaterial, dummyObjectTransform};
    m_dummyObjectIdentifier = m_dummyRenderScene->AddRenderObject(dummyObjectCreateInfo);

    m_viewportViewState = RenderViewState::Create({});
}