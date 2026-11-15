#include "../Public/ForwardRenderer.h"
#include "VulkanRHLCommandBuffer.h"
#include "Configurations/RenderConfiguration.h"
#include "Resources/VulkanRHLTexture.h"
#include "VulkanGlobals.h"
#include "ModuleGlobals.h"
#include "VulkanRHLModule.h"
#include "VulkanDefinitions.h"
#include "Shaders/Shader.h"
#include "Shaders/ScreenPassShader.h"
#include "Shaders/SkyboxPassShader.h"

using Photon::Module::g_activeModuleSequence;

IMPLEMENT_GLOBAL_SHADER_UNIFORM_STRUCT(ViewUniformData, "View")
IMPLEMENT_SHADER_UNIFORM_STRUCT(ObjectUniformData, "Object")
IMPLEMENT_GLOBAL_SHADER_UNIFORM_STRUCT(EnvironmentUniformData, "Environment")

ForwardRenderer::~ForwardRenderer() {
    delete m_depthTexture;
    delete m_environmentUniformBuffer;
    delete m_viewUniformBuffer;
    delete m_objectUniformBuffer;
}

ForwardRenderer::ForwardRenderer() {
    VulkanRHLModule* vulkanRHLModule;
    if (!g_activeModuleSequence->TryResolveModule(vulkanRHLModule))
        return;

    m_vulkanDynamicRHL = vulkanRHLModule->GetVulkanDynamicRHL();
    RHLUniformBufferCreateInfo uniformBufferCreateInfo{VulkanRHLBufferUpdateFrequency::Volatile};
    m_viewUniformBuffer = m_vulkanDynamicRHL->CreateRHLUniformBuffer<ViewUniformData>(uniformBufferCreateInfo);
    m_environmentUniformBuffer = m_vulkanDynamicRHL->CreateRHLUniformBuffer<EnvironmentUniformData>(uniformBufferCreateInfo);
    m_objectUniformBuffer = m_vulkanDynamicRHL->CreateRHLUniformBuffer<ObjectUniformData>(uniformBufferCreateInfo);
    m_sharedBilinearClampedSampler = m_vulkanDynamicRHL->PoolRHLSampler({
        VulkanRHLSampleFilter::Bilinear,
        VulkanRHLSampleAddressMode::ClampToEdge,
        VulkanRHLSampleAddressMode::ClampToEdge,
        VulkanRHLSampleAddressMode::ClampToEdge
    });
}

void ForwardRenderer::Render(const RenderSceneInput& renderSceneInput, VulkanRHLCommandBuffer* rhlCommandBuffer) {
    if (renderSceneInput.m_renderTarget == nullptr)
        return;

    const uint32_t curRenderWidth = renderSceneInput.m_renderTarget->GetVulkanRHLTexture()->GetExtent().x;
    const uint32_t curRenderHeight = renderSceneInput.m_renderTarget->GetVulkanRHLTexture()->GetExtent().y;
    if (curRenderWidth != m_prevRenderWidth
        || curRenderHeight != m_prevRenderHeight) {
        CreateDepthTexture(rhlCommandBuffer, curRenderWidth, curRenderHeight);
        m_prevRenderWidth = curRenderWidth;
        m_prevRenderHeight = curRenderHeight;
    }

    const RenderView& renderView = renderSceneInput.m_renderViewCollection.m_renderView;
    ViewUniformData viewUniformData{};
    viewUniformData.worldToView = renderView.m_worldToViewMatrix;
    viewUniformData.viewToClip = renderView.m_viewToClipMatrix;
    viewUniformData.worldToClip = renderView.m_viewToClipMatrix * renderView.m_worldToViewMatrix;
    viewUniformData.clipToWorld = glm::inverse(viewUniformData.worldToClip);
    viewUniformData.worldCameraOrigin = renderView.m_worldCameraOrigin;
    viewUniformData.time = renderView.m_time;
    VulkanRHLUniformResourceTableWrite<ViewUniformData> viewResourceTableWrite{};
    viewResourceTableWrite.WriteSampler("sharedBilinearClampedSampler", m_sharedBilinearClampedSampler);
    rhlCommandBuffer->WriteUniformBuffer(m_viewUniformBuffer, &viewUniformData, viewResourceTableWrite.GetResourceWrites());
    rhlCommandBuffer->SetGlobalUniformBuffer(m_viewUniformBuffer);

    VulkanRHLUniformResourceTableWrite<EnvironmentUniformData> environmentTableWrite{};
    environmentTableWrite.WriteTexture("skyboxTexture", renderSceneInput.m_renderScene.m_skyboxTexture);
    rhlCommandBuffer->WriteUniformBuffer(m_environmentUniformBuffer, nullptr, environmentTableWrite.GetResourceWrites());
    rhlCommandBuffer->SetGlobalUniformBuffer(m_environmentUniformBuffer);

    VulkanRHLTexture* rhlTextureTarget = renderSceneInput.m_renderTarget->GetVulkanRHLTexture();
    rhlCommandBuffer->Transition({rhlTextureTarget, VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::AutoUniform,
        VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::RenderTarget});

    const RenderRect& renderRect = renderSceneInput.m_renderViewCollection.m_renderView.m_renderRect;
    VulkanRHLRect rhlRenderRect = RenderRectToRHL(renderRect);
    VulkanRHLRenderPassBeginInfo beginInfo{};
    beginInfo.m_colorAttachments = {
        VulkanRHLRenderPassColorAttachmentInput{rhlTextureTarget, Photon::RenderConfiguration::g_frameClearColor}
    };
    beginInfo.m_depthAttachment = VulkanRHLRenderPassDepthAttachmentInput(m_depthTexture, Photon::RenderConfiguration::g_depthClearValue);
    beginInfo.m_renderAffectedRect = rhlRenderRect;
    rhlCommandBuffer->BeginRenderPass(beginInfo);
    rhlCommandBuffer->SetViewport({renderRect.m_xMin, renderRect.m_yMin, 0.0f, renderRect.m_xMax, renderRect.m_yMax, 1.0f});
    rhlCommandBuffer->SetScissor(rhlRenderRect);

    const RenderObject& renderObject = renderSceneInput.m_renderScene.m_renderObject;
    VulkanRHLGraphicsPipelineDescriptor desc{};
    desc.AddVertexStage(VulkanRHLVertexShadingStage()
            .SetVertexLayout(renderObject.m_vertexInput->GetVertexLayout())
            .SetVertexShader(renderObject.m_vertexShader))
        .AddPrimitiveAssemblyStage(VulkanRHLPrimitiveAssemblyStage()
            .SetPrimitiveType(renderObject.m_primitiveType))
        .AddFragmentStage(VulkanRHLFragmentShadingStage()
            .SetFragmentShader(renderObject.m_fragmentShader))
        .AddPresentationStage(VulkanRHLPresentationStage()
            .AddColorAttachment(rhlTextureTarget->GetFormat())
            .SetDepthAttachment(m_depthTexture->GetFormat()));

    rhlCommandBuffer->BindPipeline(desc);

    rhlCommandBuffer->Transition({renderObject.m_baseColorTexture,
        VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::AutoUniform,
        VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::GFXShaderRead});

    rhlCommandBuffer->SetTexture(renderObject.m_fragmentShader, renderObject.m_baseColorTexture, renderObject.m_fragmentShader->ResolveResourceIndex("Material_baseColorTexture"));
    rhlCommandBuffer->SetSampler(renderObject.m_fragmentShader, renderObject.m_baseColorSampler, renderObject.m_fragmentShader->ResolveResourceIndex("Material_baseColorSampler"));

    rhlCommandBuffer->BindVertexInput(renderObject.m_vertexInput);

    ObjectUniformData objectUniformData{renderObject.m_localToWorldMatrix};
    rhlCommandBuffer->WriteUniformBuffer(m_objectUniformBuffer, &objectUniformData);
    rhlCommandBuffer->SetUniformBuffer(renderObject.m_vertexShader, m_objectUniformBuffer, renderObject.m_vertexShader->ResolveResourceIndex("Object"));
    rhlCommandBuffer->DrawMeshIndexed(renderObject.m_indexBuffer, renderObject.m_indexCount);

    VulkanRHLFragmentShader* skyboxFragmentShader = GET_GLOBAL_SHADER(SkyboxPassFS);
    VulkanRHLGraphicsPipelineDescriptor skyboxPassDesc{};
    skyboxPassDesc.AddVertexStage(VulkanRHLVertexShadingStage()
            .SetVertexLayout(m_vulkanDynamicRHL->PoolRHLVertexLayout({}))
            .SetVertexShader(GET_GLOBAL_SHADER(ScreenPassVS)))
        .AddPrimitiveAssemblyStage(VulkanRHLPrimitiveAssemblyStage()
            .SetPrimitiveType(Photon::Vulkan::RHLPrimitiveType::Triangle))
        .AddFragmentStage(VulkanRHLFragmentShadingStage()
            .SetFragmentShader(skyboxFragmentShader))
        .AddPresentationStage(VulkanRHLPresentationStage()
            .AddColorAttachment(rhlTextureTarget->GetFormat())
            .SetDepthAttachment(m_depthTexture->GetFormat()));

    rhlCommandBuffer->BindPipeline(skyboxPassDesc);
    rhlCommandBuffer->DrawPrimitive(3);

    rhlCommandBuffer->EndRenderPass();
}

VulkanRHLRect ForwardRenderer::RenderRectToRHL(const RenderRect &renderRect) {
    return VulkanRHLRect(static_cast<uint32_t>(renderRect.m_xMin), static_cast<uint32_t>(renderRect.m_yMin),
        static_cast<uint32_t>(renderRect.m_xMax), static_cast<uint32_t>(renderRect.m_yMax));
}

void ForwardRenderer::CreateDepthTexture(VulkanRHLCommandBuffer* rhlCommandBuffer, uint32_t width, uint32_t height) {
    if (m_depthTexture != nullptr)
        delete m_depthTexture;

    RHLTextureCreateInfo createInfo{VulkanRHLTextureType::T_2D, VulkanRHLFormat::FI_DepthOnly,
        VulkanRHLTextureUsage::DepthStencilTarget, glm::u32vec3(width, height, 1u), 1u, 1u,
        VulkanRHLPipelineUsage::DepthTarget};
    m_depthTexture = m_vulkanDynamicRHL->CreateRHLTexture(createInfo);

    rhlCommandBuffer->Transition({m_depthTexture, VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::None,
        VulkanRHLPipeline::Graphics, VulkanRHLPipelineUsage::DepthTarget});
}
