#include "../Public/ViewportInteractor.h"
#include "ModuleGlobals.h"
#include "RendererFactory.h"
#include "Viewport.h"
#include "VulkanRHLCommandBufferImmediate.h"
#include "VulkanRHLModule.h"
#include "Shaders/DummyTriangleShader.h"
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

using Photon::Module::g_activeModuleSequence;

ViewportInteractor::~ViewportInteractor() {
    delete m_renderer;
    delete m_baseColorTexture;
    delete m_skyboxTexture;
    delete m_dummyObjectVertexBuffer;
    delete m_dummyObjectColorsVertexBuffer;
    delete m_dummyObjectIndexBuffer;
    delete m_dummyObjectVertexInput;
}

ViewportInteractor::ViewportInteractor(VulkanRHLCommandBufferImmediate *rhlCommandBuffer) {
    CreateDummyRenderObject(rhlCommandBuffer);
}

void ViewportInteractor::ConnectViewport(Viewport *viewport) {
    m_viewport = viewport;
}

void ViewportInteractor::RenderViewport(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) const {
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
    RenderSceneInput renderSceneInput{};
    renderSceneInput.m_renderTarget = m_viewport;
    renderSceneInput.m_renderViewCollection.m_renderView = RenderView(RenderRect(0, static_cast<float>(m_viewport->GetWidth()),
        0, static_cast<float>(m_viewport->GetHeight())), worldToViewMatrix, viewToClipMatrix, cameraPosition, elapsedTime);
    glm::mat4 localToWorldMatrix = glm::mat4(1.0f);
    localToWorldMatrix = glm::translate(localToWorldMatrix, glm::vec3(0.0f, 0.0f, 0.0f));
    renderSceneInput.m_renderScene.m_renderObject = RenderObject(
        m_dummyObjectVertexInput,
        m_dummyObjectIndexBuffer,
        m_dummyObjectIndexCount,
        GET_GLOBAL_SHADER(DummyTriangleVS),
        GET_GLOBAL_SHADER(DummyTriangleFS),
        localToWorldMatrix,
        Photon::Vulkan::RHLPrimitiveType::Triangle,
        m_baseColorTexture,
        m_baseColorSampler);
    renderSceneInput.m_renderScene.m_skyboxTexture = m_skyboxTexture;
    m_renderer->Render(renderSceneInput, rhlCommandBuffer);
    m_viewport->EndRendering(rhlCommandBuffer);
}

void ViewportInteractor::ChangeViewportSize(uint32_t windowWidth, uint32_t windowHeight) {
    m_viewport->ChangeSize(windowWidth, windowHeight);
}

void ViewportInteractor::CreateDummyRenderObject(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) {
    VulkanRHLModule* rhlModule;
    if (!g_activeModuleSequence->TryResolveModule(rhlModule))
        return;

    VulkanDynamicRHL* vulkanDynamicRHL = rhlModule->GetVulkanDynamicRHL();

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

    std::array<glm::vec3, 24> dummyColors = {
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.8f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.7f, 0.3f, 0.3f),

        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.1f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.5f, 0.3f),

        glm::vec3(0.1f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.7f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),

        glm::vec3(0.3f, 0.3f, 0.8f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.5f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),

        glm::vec3(0.1f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.8f),
        glm::vec3(0.3f, 0.3f, 0.3f),

        glm::vec3(0.7f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.5f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f)
    };

    std::array<uint16_t, 36> dummyIndices = {
        0, 1, 2, 0, 2, 3,
        4, 5, 6, 4, 6, 7,
        8, 9, 10, 8, 10, 11,
        12, 13, 14, 12, 14, 15,
        16, 17, 18, 16, 18, 19,
        20, 21, 22, 20, 22, 23
    };

    const uint32_t dummyVertexDataStride = sizeof(glm::vec3);
    const uint64_t dummyVerticesDataSize = dummyVertexDataStride * dummyVertices.size();
    RHLBufferCreateInfo vertexBufferCreateInfo{dummyVerticesDataSize, dummyVertexDataStride,
        VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::VertexBuffer};
    InOutCreateParams<Photon::Result> vertexBufferInOut{};
    m_dummyObjectVertexBuffer = vulkanDynamicRHL->CreateRHLBuffer(vertexBufferCreateInfo, &vertexBufferInOut);
    if (vertexBufferInOut.m_result != Photon::Result::Success)
        return;

    void* vertexWriteRange = rhlCommandBuffer->BeginWriteBuffer(m_dummyObjectVertexBuffer, 0, dummyVerticesDataSize);
    memcpy(vertexWriteRange, dummyVertices.data(), dummyVerticesDataSize);
    rhlCommandBuffer->EndWriteBuffer(m_dummyObjectVertexBuffer);

    const uint32_t dummyVertexUVDataStride = sizeof(glm::vec2);
    const uint64_t dummyVerticesUVDataSize = dummyVertexUVDataStride * dummyUVs.size();
    RHLBufferCreateInfo vertexBufferUVCreateInfo{dummyVerticesUVDataSize, dummyVertexUVDataStride,
        VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::VertexBuffer};
    InOutCreateParams<Photon::Result> vertexBufferUVInOut{};
    m_dummyObjectUVVertexBuffer = vulkanDynamicRHL->CreateRHLBuffer(vertexBufferUVCreateInfo, &vertexBufferUVInOut);
    if (vertexBufferInOut.m_result != Photon::Result::Success)
        return;

    void* vertexUVWriteRange = rhlCommandBuffer->BeginWriteBuffer(m_dummyObjectUVVertexBuffer, 0, dummyVerticesUVDataSize);
    memcpy(vertexUVWriteRange, dummyUVs.data(), dummyVerticesUVDataSize);
    rhlCommandBuffer->EndWriteBuffer(m_dummyObjectUVVertexBuffer);

    const uint64_t dummyColorsDataStride = sizeof(glm::vec3);
    const uint64_t dummyColorsDataSize = dummyColorsDataStride * dummyColors.size();
    RHLBufferCreateInfo colorVertexBufferCreateInfo{dummyColorsDataSize, dummyColorsDataStride,
        VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::VertexBuffer};
    InOutCreateParams<Photon::Result> colorsInOut{};
    m_dummyObjectColorsVertexBuffer = vulkanDynamicRHL->CreateRHLBuffer(colorVertexBufferCreateInfo, &colorsInOut);
    if (colorsInOut.m_result != Photon::Result::Success)
        return;

    glm::vec3* colorsBuffer = static_cast<glm::vec3*>(rhlCommandBuffer->BeginWriteBuffer(m_dummyObjectColorsVertexBuffer, 0, dummyColorsDataSize));
    for (size_t i = 0; i < dummyColors.size(); i++) {
        colorsBuffer[i] = dummyColors[i];
    }
    rhlCommandBuffer->EndWriteBuffer(m_dummyObjectColorsVertexBuffer);

    const uint64_t dummyIndicesDataSize = sizeof(uint16_t) * dummyIndices.size();
    RHLBufferCreateInfo indexBufferCreateInfo{dummyIndicesDataSize, sizeof(uint16_t),
        VulkanRHLBufferUpdateFrequency::Static, VulkanRHLBufferUsage::IndexBuffer};
    InOutCreateParams<Photon::Result> indexBufferInOut{};
    m_dummyObjectIndexBuffer = vulkanDynamicRHL->CreateRHLBuffer(indexBufferCreateInfo, &indexBufferInOut);
    if (indexBufferInOut.m_result != Photon::Result::Success)
        return;

    void* indexWriteRange = rhlCommandBuffer->BeginWriteBuffer(m_dummyObjectIndexBuffer, 0, dummyIndicesDataSize);
    memcpy(indexWriteRange, dummyIndices.data(), dummyIndicesDataSize);
    rhlCommandBuffer->EndWriteBuffer(m_dummyObjectIndexBuffer);

    VulkanRHLVertexLayoutDescriptor layoutDescriptor{};
    layoutDescriptor.AddStreamDescription({0, dummyVertexDataStride, VulkanRHLVertexInputRate::PerVertex});
    layoutDescriptor.AddStreamDescription({1, dummyVertexUVDataStride, VulkanRHLVertexInputRate::PerVertex});
    layoutDescriptor.AddStreamDescription({2, dummyColorsDataStride, VulkanRHLVertexInputRate::PerVertex});

    layoutDescriptor.AddVertexDescription({VulkanRHLShaderSemantic(VulkanRHLShaderSemanticType::Position, 0),
        VulkanRHLFormat::FE_R32G32B32_SFloat, 0, 0});
    layoutDescriptor.AddVertexDescription({VulkanRHLShaderSemantic(VulkanRHLShaderSemanticType::TexCoord, 0),
        VulkanRHLFormat::FE_R32G32_Sfloat, 1, 0});
    layoutDescriptor.AddVertexDescription({VulkanRHLShaderSemantic(VulkanRHLShaderSemanticType::Color, 0),
        VulkanRHLFormat::FE_R32G32B32_SFloat, 2, 0});

    std::vector<VulkanRHLVertexStream> vertexStreams = {
        {0, m_dummyObjectVertexBuffer},
        {1, m_dummyObjectUVVertexBuffer},
        {2, m_dummyObjectColorsVertexBuffer}
    };
    m_dummyObjectVertexInput = rhlModule->GetVulkanDynamicRHL()->CreateVertexInput({layoutDescriptor, vertexStreams});
    m_dummyObjectIndexCount = dummyIndices.size();

    m_renderer = Photon::RendererFactory::CreateRenderer(RendererType::Forward);

    const std::filesystem::path containerPath = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/EngineResources/container.jpg";
    int containerResX, containerResY, containerChannelsCount;
    stbi_uc* containerPixels = stbi_load(containerPath.string().c_str(), &containerResX, &containerResY,
        &containerChannelsCount, STBI_rgb_alpha);

    RHLTextureCreateInfo baseColorTexCreateInfo{
        VulkanRHLTextureType::T_2D,
        VulkanRHLFormat::FE_R8G8B8A8_Srgb,
        VulkanRHLTextureUsage::Sampled,
        glm::u32vec3(containerResX, containerResY, 1u),
        1,
        1,
        VulkanRHLPipelineUsage::GFXShaderRead
    };

    m_baseColorTexture = vulkanDynamicRHL->CreateRHLTexture(baseColorTexCreateInfo);

    VulkanRHLTextureWriteInfo baseColorTextureWriteInfo{0, 1, 0, 1};
    VulkanRHLTextureWrite baseColorTextureWrite = rhlCommandBuffer->BeginWriteTexture(m_baseColorTexture, baseColorTextureWriteInfo);
    memcpy(baseColorTextureWrite.m_mipWriteResults[0].m_writeDest, containerPixels, baseColorTextureWrite.m_mipWriteResults[0].m_writeSize);
    rhlCommandBuffer->EndWriteTexture(m_baseColorTexture, baseColorTextureWriteInfo);

    VulkanRHLSamplerDescriptor baseColorSamplerDesc(
        VulkanRHLSampleFilter::Trilinear,
        VulkanRHLSampleAddressMode::Repeat,
        VulkanRHLSampleAddressMode::Repeat,
        VulkanRHLSampleAddressMode::Repeat
        );
    m_baseColorSampler = vulkanDynamicRHL->PoolRHLSampler(baseColorSamplerDesc);

    stbi_image_free(containerPixels);

    const std::array<const char*, 6> skyboxFaceNames = {"px.png", "nx.png", "py.png", "ny.png", "pz.png", "nz.png"};
    std::array<stbi_uc*, 6> skyboxFacePixels{};
    int skyboxFaceResX = 0, skyboxFaceResY = 0;
    for (size_t faceIndex = 0; faceIndex < skyboxFaceNames.size(); faceIndex++) {
        const std::filesystem::path facePath = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/EngineResources" / skyboxFaceNames[faceIndex];
        int faceResX, faceResY, faceChannelsCount;
        skyboxFacePixels[faceIndex] = stbi_load(facePath.string().c_str(), &faceResX, &faceResY, &faceChannelsCount, STBI_rgb_alpha);
        assert(skyboxFacePixels[faceIndex] != nullptr);
        if (faceIndex == 0) {
            skyboxFaceResX = faceResX;
            skyboxFaceResY = faceResY;
        }
        assert(faceResX == skyboxFaceResX && faceResY == skyboxFaceResY && faceResX == faceResY);
    }

    RHLTextureCreateInfo skyboxTexCreateInfo{
        VulkanRHLTextureType::T_Cube,
        VulkanRHLFormat::FE_R8G8B8A8_Srgb,
        VulkanRHLTextureUsage::Sampled,
        glm::u32vec3(skyboxFaceResX, skyboxFaceResY, 1u),
        1,
        6,
        VulkanRHLPipelineUsage::GFXShaderRead
    };

    m_skyboxTexture = vulkanDynamicRHL->CreateRHLTexture(skyboxTexCreateInfo);

    VulkanRHLTextureWriteInfo skyboxTextureWriteInfo{0, 1, 0, 6};
    VulkanRHLTextureWrite skyboxTextureWrite = rhlCommandBuffer->BeginWriteTexture(m_skyboxTexture, skyboxTextureWriteInfo);
    VulkanRHLTextureWriteAccessView<uint8_t> skyboxWriteAccess(skyboxTextureWrite.m_mipWriteResults[0]);
    const uint64_t skyboxFaceRowSize = static_cast<uint64_t>(skyboxFaceResX) * 4u;
    for (size_t faceIndex = 0; faceIndex < skyboxFacePixels.size(); faceIndex++) {
        const uint8_t* faceSource = skyboxFacePixels[faceIndex];
        for (int row = 0; row < skyboxFaceResY; row++)
            memcpy(skyboxWriteAccess[faceIndex][0][row][0], faceSource + row * skyboxFaceRowSize, skyboxFaceRowSize);
    }
    rhlCommandBuffer->EndWriteTexture(m_skyboxTexture, skyboxTextureWriteInfo);

    for (stbi_uc* facePixels : skyboxFacePixels)
        stbi_image_free(facePixels);
}