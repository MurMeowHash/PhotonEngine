#pragma once

#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanPipeline.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include "Shaders/VulkanShaderPipeline.h"
#include "VulkanPipelineInternalState.h"
#include "VertexFactory/VulkanRHLVertexLayout.h"
#include "Resources/VulkanRHLFormat.h"

class VulkanDevice;
class VulkanRHLShader;

struct VulkanGraphicsPipelineCreateInfo {
    VulkanDevice* m_vulkanDevice;
    VulkanShaderPipeline m_shaderPipeline;
    VulkanRHLVertexLayout* m_vertexLayout;
    vk::PrimitiveTopology m_primitiveTopology;
    const std::vector<VulkanRHLFormat>* m_colorAttachments;
    VulkanRHLFormat m_depthAttachment;
};

class VulkanGraphicsPipeline : public VulkanPipeline {
public:
    ~VulkanGraphicsPipeline() override;
    static VulkanGraphicsPipeline* Create(const VulkanGraphicsPipelineCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] VulkanPipelineVertexInputState* GetVertexInputState() const;
    [[nodiscard]] const VulkanShaderPipeline& GetShaderPipeline() const;

private:
    struct VulkanDynamicRenderingInfo {
        std::vector<vk::Format> m_colorFormats;
        vk::PipelineRenderingCreateInfo m_vulkanCreateInfo;
    };

    VulkanPipelineVertexInputState* m_vertexInputState = nullptr;
    VulkanShaderPipeline m_shaderPipeline{};

    [[nodiscard]] static bool TryGatherDynamicRenderingInfo(VulkanDevice* vulkanDevice, const std::vector<VulkanRHLFormat>& colorAttachments,
        VulkanRHLFormat depthAttachment, VulkanDynamicRenderingInfo& outInfo);
};
