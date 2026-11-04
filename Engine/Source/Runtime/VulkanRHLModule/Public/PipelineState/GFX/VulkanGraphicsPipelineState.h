#pragma once
#include "PipelineState/VulkanPipelineState.h"
#include "VulkanGraphicsPipelineStateBlueprint.h"
#include "PipelineState/GFX/VulkanViewportPipelineStateProperty.h"
#include "PipelineState/GFX/VulkanScissorPipelineStateProperty.h"
#include "PipelineState/GFX/VulkanGraphicsPipelineStateProperty.h"
#include "PipelineState/GFX/VulkanVertexStreamPipelineStateProperty.h"
#include "PipelineState/GFX/VulkanGraphicsDescriptorsPipelineStateProperty.h"

class VulkanDevice;

class VulkanGraphicsPipelineState final : public VulkanPipelineState<VulkanGraphicsPipelineStateBlueprint> {
public:
    ~VulkanGraphicsPipelineState() override;

    void Reset() override;
protected:
    void CommitInternal(VulkanRHLCommandWorkContext* workContext) override;
    void InvalidatePropertiesDirtyFlag() override;

public:
    explicit VulkanGraphicsPipelineState(VulkanDevice* vulkanDevice);

    void SetGraphicsPipeline(VulkanGraphicsPipeline* graphicsPipeline);
    void SetViewport(const vk::Viewport& viewport);
    void SetScissor(const vk::Rect2D& scissor);
    void SetVertexStream(uint32_t streamSource, VulkanRHLBuffer* vertexBuffer);
    void SetUniformBuffer(VulkanRHLShaderStage shaderStage, VulkanRHLUniformBuffer* rhlUniformBuffer, uint32_t bindingIndex);

private:
    enum { PropertiesCount = 5 };

    VulkanGraphicsPipelineStateProperty m_pipeline;
    VulkanViewportPipelineStateProperty m_viewport;
    VulkanScissorPipelineStateProperty m_scissor;
    VulkanVertexStreamPipelineStateProperty m_vertexStream;
    VulkanGraphicsDescriptorsPipelineStateProperty m_descriptors;

    std::array<IVulkanPipelineStateProperty*, PropertiesCount> m_properties {
        &m_pipeline,
        &m_viewport,
        &m_scissor,
        &m_vertexStream,
        &m_descriptors
    };
};
