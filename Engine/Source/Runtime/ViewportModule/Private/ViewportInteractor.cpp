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

using Photon::Module::g_activeModuleSequence;

ViewportInteractor::~ViewportInteractor() {
    stbi_image_free(m_containerPixels);
    delete m_renderer;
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

    VulkanRHLTexture* renderTargetRHLTexture = m_viewport->GetVulkanRHLTexture();

    VulkanRHLTextureWriteInfo writeInfo{0, 1, 0, 1};
    VulkanRHLTextureWrite textureWrite = rhlCommandBuffer->BeginWriteTexture(renderTargetRHLTexture, writeInfo);
    const VulkanRHLTextureWriteRange& mipWriteRange = textureWrite.m_mipWriteResults[0];
    memset(mipWriteRange.m_writeDest, 0, mipWriteRange.m_writeSize);

    VulkanRHLTextureWriteAccessView<uint8_t> textureWriteAccess(mipWriteRange);
    const uint8_t* containerPixels = static_cast<const uint8_t*>(m_containerPixels);

    const float elapsedTime = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_startTime).count();
    uint8_t sinColorUnit = static_cast<uint8_t>((std::sin(elapsedTime) * 0.5f + 0.5f) * 255.0f);
    uint8_t cosColorUnit = static_cast<uint8_t>((std::cos(elapsedTime) * 0.5f + 0.5f) * 255.0f);
    glm::u8vec4 color = glm::u8vec4(sinColorUnit, cosColorUnit, 0, 1);
    for (uint32_t y = 0u; y < mipWriteRange.m_mipExtent.y; y++) {
        for (uint32_t x = 0u; x < mipWriteRange.m_mipExtent.x; x++) {
            uint8_t* destinationTexel = textureWriteAccess[0][0][y][x];
            if (y < m_containerExtent.y && x < m_containerExtent.x) {
                const uint8_t* sourceTexel = containerPixels + (static_cast<uint64_t>(y) * m_containerExtent.x + x) * 4u;
                destinationTexel[0] = sourceTexel[2];
                destinationTexel[1] = sourceTexel[1];
                destinationTexel[2] = sourceTexel[0];
                destinationTexel[3] = sourceTexel[3];
            } else {
                memcpy(destinationTexel, &color, sizeof(color));
            }
        }
    }

    rhlCommandBuffer->EndWriteTexture(renderTargetRHLTexture, writeInfo);

    /*
    const float elapsedTime = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_startTime).count();
    const float cameraOrbitAngle = elapsedTime * 0.5f;
    const float cameraOrbitRadius = 3.6f;
    glm::vec3 cameraPosition(cameraOrbitRadius * glm::sin(cameraOrbitAngle), 2.0f, cameraOrbitRadius * glm::cos(cameraOrbitAngle));
    glm::vec3 target(0.0f, 0.0f, 0.0f);
    glm::vec3 up(0.0f, 1.0f, 0.0f);

    glm::mat4 worldToViewMatrix = glm::lookAt(cameraPosition, target, up);
    glm::mat4 viewToClipMatrix = glm::perspective(glm::radians(60.0f),
        static_cast<float>(m_viewport->GetWidth()) / m_viewport->GetHeight(), 0.1f, 100.0f);
    viewToClipMatrix[1][1] *= -1.0f;
    RenderSceneInput renderSceneInput{};
    renderSceneInput.m_renderTarget = m_viewport;
    renderSceneInput.m_renderViewCollection.m_renderView = RenderView(RenderRect(0, static_cast<float>(m_viewport->GetWidth()),
        0, static_cast<float>(m_viewport->GetHeight())), worldToViewMatrix, viewToClipMatrix, elapsedTime);
    glm::mat4 localToWorldMatrix = glm::mat4(1.0f);
    localToWorldMatrix = glm::translate(localToWorldMatrix, glm::vec3(0.0f, 0.0f, 0.0f));
    renderSceneInput.m_renderScene.m_renderObject = RenderObject(
        m_dummyObjectVertexInput,
        m_dummyObjectIndexBuffer,
        m_dummyObjectIndexCount,
        GET_GLOBAL_SHADER(DummyTriangleVS),
        GET_GLOBAL_SHADER(DummyTriangleFS),
        localToWorldMatrix,
        Photon::Vulkan::RHLPrimitiveType::Triangle);
    m_renderer->Render(renderSceneInput, rhlCommandBuffer);
    */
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

    std::array<glm::vec3, 8> dummyVertices = {
        glm::vec3(-0.5f, -0.5f, 0.5f),
        glm::vec3(0.5f, -0.5f, 0.5f),
        glm::vec3(0.5f, 0.5f, 0.5f),
        glm::vec3(-0.5f, 0.5f, 0.5f),
        glm::vec3(-0.5f, -0.5f, -0.5f),
        glm::vec3(0.5f, -0.5f, -0.5f),
        glm::vec3(0.5f, 0.5f, -0.5f),
        glm::vec3(-0.5f, 0.5f, -0.5f)
    };

    std::array<glm::vec3, 8> dummyColors = {
        glm::vec3(0.7f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.8f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.3f, 0.5f, 0.3f),
        glm::vec3(0.3f, 0.3f, 0.3f),
        glm::vec3(0.1f, 0.3f, 0.3f)
    };

    std::array<uint16_t, 36> dummyIndices = {
        3, 2, 1, 3, 1, 0,
        6, 7, 4, 6, 4, 5,
        7, 3, 0, 7, 0, 4,
        2, 6, 5, 2, 5, 1,
        7, 6, 2, 7, 2, 3,
        0, 1, 5, 0, 5, 4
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
    layoutDescriptor.AddStreamDescription({1, dummyColorsDataStride, VulkanRHLVertexInputRate::PerVertex});
    layoutDescriptor.AddVertexDescription({VulkanRHLShaderSemantic(VulkanRHLShaderSemanticType::Position, 0),
        VulkanRHLFormat::FE_R32G32B32_Float, 0, 0});
    layoutDescriptor.AddVertexDescription({VulkanRHLShaderSemantic(VulkanRHLShaderSemanticType::Color, 0),
        VulkanRHLFormat::FE_R32G32B32_Float, 1, 0});

    std::vector<VulkanRHLVertexStream> vertexStreams = {
        {0, m_dummyObjectVertexBuffer},
        {1, m_dummyObjectColorsVertexBuffer}
    };
    m_dummyObjectVertexInput = rhlModule->GetVulkanDynamicRHL()->CreateVertexInput({layoutDescriptor, vertexStreams});
    m_dummyObjectIndexCount = dummyIndices.size();

    m_renderer = Photon::RendererFactory::CreateRenderer(RendererType::Forward);

    const std::filesystem::path containerPath = Photon::Core::PlatformInteractor::GetEngineDirectory() / "Assets/EngineResources/container.jpg";
    int containerResX, containerResY, containerChannelsCount;
    m_containerPixels = stbi_load(containerPath.string().c_str(), &containerResX, &containerResY,
        &containerChannelsCount, STBI_rgb_alpha);
    m_containerExtent = glm::u32vec3(containerResX, containerResY, 1u);
}