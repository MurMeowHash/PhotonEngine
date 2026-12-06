#pragma once

#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanRHLComputeWorkContext.h"
#include "Pipelines/VulkanRHLPipelineDescriptor.h"
#include "PipelineState/GFX/VulkanGraphicsPipelineState.h"
#include <glm/glm.hpp>
#include "VulkanGlobals.h"
#include "Rect.h"
#include "VertexFactory/VulkanRHLVertexInput.h"
#include "Resources/VulkanRHLSampler.h"
#include "Resources/VulkanRHLTexture.h"
#include <optional>

struct VulkanRHLViewportBounds {
    float m_minX;
    float m_minY;
    float m_minZ;
    float m_maxX;
    float m_maxY;
    float m_maxZ;
};

union VulkanRHLClearValue {
    glm::vec4 m_colorValue;
    float m_depthValue;

    [[nodiscard]] static VulkanRHLClearValue CreateColor(const glm::vec4& colorValue) {
        VulkanRHLClearValue clearValue{};
        clearValue.m_colorValue = colorValue;
        return clearValue;
    }

    [[nodiscard]] static VulkanRHLClearValue CreateDepth(float depthValue) {
        VulkanRHLClearValue clearValue{};
        clearValue.m_depthValue = depthValue;
        return clearValue;
    }
};

enum class VulkanRHLAttachmentLoadOp : uint32_t {
    Clear = 0u,
    Load = 1u,
};

namespace Vulkan {
    [[nodiscard]] inline vk::ClearValue RHLColorClearValueToVulkan(const VulkanRHLClearValue& clearValue) {
        return vk::ClearValue(vk::ClearColorValue(clearValue.m_colorValue.r, clearValue.m_colorValue.g, clearValue.m_colorValue.b, clearValue.m_colorValue.a));
    }

    [[nodiscard]] inline vk::ClearValue RHLDepthClearValueToVulkan(const VulkanRHLClearValue& clearValue) {
        return vk::ClearValue(vk::ClearDepthStencilValue(clearValue.m_depthValue));
    }

    [[nodiscard]] inline vk::Rect2D MathRectToVulkan(const UInt32Rect& rect) {
        return vk::Rect2D(vk::Offset2D(static_cast<int32_t>(rect.m_minX), static_cast<int32_t>(rect.m_minY)),
            vk::Extent2D(rect.GetWidth(), rect.GetHeight()));
    }

    [[nodiscard]] inline vk::AttachmentLoadOp RHLAttachmentLoadOpToVulkan(VulkanRHLAttachmentLoadOp loadOp) {
        switch (loadOp) {
            case VulkanRHLAttachmentLoadOp::Clear:
                return vk::AttachmentLoadOp::eClear;
            case VulkanRHLAttachmentLoadOp::Load:
                return vk::AttachmentLoadOp::eLoad;
            default:
                assert(false);
                return vk::AttachmentLoadOp::eNone;
        }
    }
}

struct VulkanRHLRenderPassAttachmentInput {
    VulkanRHLTexture* m_rhlTexture;
    VulkanRHLClearValue m_clearValue;
    VulkanRHLAttachmentLoadOp m_loadOp;
};

struct VulkanRHLRenderPassBeginInfo {
    std::span<VulkanRHLRenderPassAttachmentInput> m_colorAttachments;
    std::optional<VulkanRHLRenderPassAttachmentInput> m_depthAttachment;
    UInt32Rect m_renderAffectedRect;
};

struct VulkanRHLGraphicsWorkContextCreateInfo {

};

class VulkanRHLGraphicsWorkContext final : public VulkanRHLComputeWorkContext {
public:
    ~VulkanRHLGraphicsWorkContext() override;

    void Reset() override;

    [[nodiscard]] Photon::Result Execute() override;

public:
    static VulkanRHLGraphicsWorkContext* Create([[maybe_unused]] const VulkanRHLGraphicsWorkContextCreateInfo& createInfo,
                                                InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void SetViewport(const VulkanRHLViewportBounds& viewportRect);
    void SetScissor(const UInt32Rect& scissorRect);
    void BindPipeline(const VulkanRHLGraphicsPipelineDescriptor& pipelineDesc);
    void BindVertexInput(VulkanRHLVertexInput* vertexInput);
    void DrawPrimitive(uint32_t vertexCount);
    void DrawMeshIndexed(VulkanRHLBuffer* indexBuffer, uint32_t indexCount);
    void BeginRenderPass(const VulkanRHLRenderPassBeginInfo& passBeginInfo);
    void EndRenderPass();
    void SetUniformBuffer(VulkanRHLShader* rhlShader, VulkanRHLUniformBuffer* rhlUniformBuffer, uint32_t resourceIndex);
    void SetSampler(VulkanRHLShader* rhlShader, VulkanRHLSampler* rhlSampler, uint32_t resourceIndex);
    void SetTexture(VulkanRHLShader* rhlShader, VulkanRHLTexture* rhlTexture, uint32_t resourceIndex);
    void SetPipelineUniformBuffer(VulkanRHLUniformBuffer* rhlUniformBuffer);
    void SetPipelineSampler(VulkanRHLSampler* rhlSampler, std::string_view resourceName);
    void SetPipelineTexture(VulkanRHLTexture* rhlTexture, std::string_view resourceName);

private:
    VulkanGraphicsPipelineState* m_pendingGFXState = nullptr;

    void ApplyGlobalUniformBuffers(VulkanRHLShaderStage shaderStage, VulkanGraphicsPipeline* gfxPipeline);
};