#pragma once

#include "VulkanRHLGraphicsWorkContext.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include <unordered_map>
#include "VulkanDefinitions.h"
#include "Resources/VulkanRHLTextureWrite.h"
#include "RenderPass/VulkanRHLRenderPassState.h"

class VulkanRHLViewport;
class VulkanRHLBuffer;
class VulkanRHLUniformBuffer;

struct VulkanRHLCommandBufferCreateInfo {

};

struct VulkanRHLTextureTransition {
    VulkanRHLTexture* m_rhlTexture;
    VulkanRHLPipeline m_srcPipeline;
    VulkanRHLPipelineUsage m_srcPipelineUsage;
    VulkanRHLPipeline m_destPipeline;
    VulkanRHLPipelineUsage m_destPipelineUsage;
};

class VulkanRHLCommandBuffer {
public:
    virtual ~VulkanRHLCommandBuffer();

    template<std::derived_from<VulkanRHLCommandBuffer> TCommandBuffer>
    static TCommandBuffer* Create([[maybe_unused]] const VulkanRHLCommandBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) {
        InOutCreateParams<Photon::Result> contextInOutCreateParams{};
        VulkanRHLGraphicsWorkContext* graphicsWorkContext = VulkanRHLGraphicsWorkContext::Create({}, &contextInOutCreateParams);
        if (contextInOutCreateParams.m_result != Photon::Result::Success) {
            Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
            return nullptr;
        }

        TCommandBuffer* instance = Photon::AllocateObject<TCommandBuffer>(inOutCreateParams);
        instance->m_rhlGraphicsWorkContext = graphicsWorkContext;
        instance->AddCommandWorkContext(graphicsWorkContext);
        Photon::PushResult(Photon::Result::Success, inOutCreateParams);
        return instance;
    }

    void Reset();

    VulkanRHLGraphicsWorkContext* GetGraphicsContext() const;
    void Transition(const VulkanRHLResourceTransitionRequestBatch& transitionRequests);
    void Transition(VulkanRHLTextureTransition&& textureTransition);

    void SetViewport(const VulkanRHLViewportBounds& viewportRect);
    void SetScissor(const UInt32Rect& scissorRect);
    void BindPipeline(const VulkanRHLGraphicsPipelineDescriptor& pipelineDesc);
    void BindPipeline(const VulkanRHLRasterDescriptor& rasterDesc);
    void BindVertexInput(VulkanRHLVertexInput* vertexInput);
    void DrawPrimitive(uint32_t vertexCount);
    void DrawMeshIndexed(VulkanRHLBuffer* indexBuffer, uint32_t indexCount);
    void BeginRenderPass(const VulkanRHLRenderPassBeginInfo& passBeginInfo);
    void EndRenderPass();

    void* BeginWriteBuffer(VulkanRHLBuffer* rhlBuffer, const VulkanRHLBufferWriteInfo& writeInfo);
    void EndWriteBuffer(VulkanRHLBuffer* rhlBuffer, const VulkanRHLBufferWriteInfo& writeInfo);
    void WriteUniformBuffer(VulkanRHLUniformBuffer* rhlUniformBuffer, const void* data,
        const VulkanRHLUniformResourceTableWrite& resourceTableWrite = {});
    VulkanRHLTextureWrite BeginWriteTexture(VulkanRHLTexture* rhlTexture, const VulkanRHLTextureWriteInfo& writeInfo);
    void EndWriteTexture(VulkanRHLTexture* rhlTexture, const VulkanRHLTextureWriteInfo& writeInfo);

    void SetUniformBuffer(VulkanRHLShader* rhlShader, VulkanRHLUniformBuffer* rhlUniformBuffer, uint32_t resourceIndex);
    void SetSampler(VulkanRHLShader* rhlShader, VulkanRHLSampler* rhlSampler, uint32_t resourceIndex);
    void SetTexture(VulkanRHLShader* rhlShader, VulkanRHLTexture* rhlTexture, uint32_t resourceIndex);
    void SetGlobalUniformBuffer(VulkanRHLUniformBuffer* rhlUniformBuffer);
    void SetPipelineUniformBuffer(VulkanRHLUniformBuffer* rhlUniformBuffer);
    void SetPipelineSampler(VulkanRHLSampler* rhlSampler, std::string_view resourceName);
    void SetPipelineTexture(VulkanRHLTexture* rhlTexture, std::string_view resourceName);
protected:
    VulkanRHLGraphicsWorkContext* m_rhlGraphicsWorkContext = nullptr;
    std::unordered_map<VulkanRHLPipeline, VulkanRHLCommandWorkContext*> m_commandWorkContexts;

private:
    VulkanRHLRenderPassState m_currentRenderPassState{};

    void AddCommandWorkContext(VulkanRHLCommandWorkContext* workContext);
    [[nodiscard]] VulkanRHLCommandWorkContext* GetCommandWorkContext(VulkanRHLPipeline pipeline) const;
};