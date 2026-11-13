#include "../../Public/Pipelines/VulkanGraphicsPipeline.h"
#include "Device/VulkanDevice.h"

VulkanGraphicsPipeline::~VulkanGraphicsPipeline() {
    delete m_vertexInputState;
}

VulkanGraphicsPipeline* VulkanGraphicsPipeline::Create(const VulkanGraphicsPipelineCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    const std::vector<vk::PipelineShaderStageCreateInfo>& shaderModulesInfo = createInfo.m_shaderPipeline.GetShaderStageCreateInfo();

    VulkanPipelineVertexInputStateCreateInfo inputStateCreateInfo(createInfo.m_vulkanDevice, createInfo.m_shaderPipeline, createInfo.m_vertexLayout);
    InOutCreateParams<Photon::Result> inputStateInOut{};
    VulkanPipelineVertexInputState* vertexInputState = VulkanPipelineVertexInputState::Create(inputStateCreateInfo, &inputStateInOut);
    if (inputStateInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(inputStateInOut.m_result, inOutCreateParams);
        return nullptr;
    }

    vk::PipelineVertexInputStateCreateInfo vertexInputStateCreateInfo{
        {},
        static_cast<uint32_t>(vertexInputState->GetVulkanVertexBindingDescriptions().size()),
        vertexInputState->GetVulkanVertexBindingDescriptions().data(),
        static_cast<uint32_t>(vertexInputState->GetVulkanVertexAttributeDescriptions().size()),
        vertexInputState->GetVulkanVertexAttributeDescriptions().data()
    };

    vk::PipelineInputAssemblyStateCreateInfo inputAssemblyInfo({}, createInfo.m_primitiveTopology);
    vk::PipelineViewportStateCreateInfo viewportInfo{};
    vk::PipelineRasterizationStateCreateInfo rasterizationInfo{};
    rasterizationInfo.polygonMode = vk::PolygonMode::eFill;
    rasterizationInfo.cullMode = vk::CullModeFlagBits::eNone;
    rasterizationInfo.lineWidth = 1.0f;
    rasterizationInfo.frontFace = vk::FrontFace::eClockwise;
    vk::PipelineMultisampleStateCreateInfo multisampleInfo{};

    vk::PipelineDepthStencilStateCreateInfo depthStencilCreateInfo{};
    depthStencilCreateInfo.depthTestEnable = vk::True;
    depthStencilCreateInfo.depthWriteEnable = vk::True;
    depthStencilCreateInfo.depthCompareOp = vk::CompareOp::eLessOrEqual;

    vk::PipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
    vk::PipelineColorBlendStateCreateInfo colorBlendInfo{};
    colorBlendInfo.attachmentCount = 1;
    colorBlendInfo.pAttachments = &colorBlendAttachment;

    const std::vector<vk::DynamicState> dynamicStates = {
        vk::DynamicState::eViewportWithCount,
        vk::DynamicState::eScissorWithCount,
    };

    vk::PipelineDynamicStateCreateInfo dynamicStateInfo({}, dynamicStates.size(), dynamicStates.data());
    VulkanPipelineLayout* pipelineLayout =
        createInfo.m_vulkanDevice->GetPipelineLayout(VulkanPipelineLayoutDescriptor(createInfo.m_shaderPipeline.GetDescriptorSetLayoutList()));

    VulkanDynamicRenderingInfo dynamicRenderingInfo{};
    if (!TryGatherDynamicRenderingInfo(createInfo.m_vulkanDevice, *createInfo.m_colorAttachments, createInfo.m_depthAttachment, dynamicRenderingInfo)) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    vk::GraphicsPipelineCreateInfo graphicsPipelineCreateInfo;
    graphicsPipelineCreateInfo.stageCount = shaderModulesInfo.size();
    graphicsPipelineCreateInfo.pStages = shaderModulesInfo.data();
    graphicsPipelineCreateInfo.pVertexInputState = &vertexInputStateCreateInfo;
    graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssemblyInfo;
    graphicsPipelineCreateInfo.pViewportState = &viewportInfo;
    graphicsPipelineCreateInfo.pRasterizationState = &rasterizationInfo;
    graphicsPipelineCreateInfo.pMultisampleState = &multisampleInfo;
    graphicsPipelineCreateInfo.pDepthStencilState = &depthStencilCreateInfo;
    graphicsPipelineCreateInfo.pColorBlendState = &colorBlendInfo;
    graphicsPipelineCreateInfo.pDynamicState = &dynamicStateInfo;
    graphicsPipelineCreateInfo.layout = pipelineLayout->GetHandle();

    vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfo = {
        graphicsPipelineCreateInfo, dynamicRenderingInfo.m_vulkanCreateInfo
    };

    vk::ResultValue<vk::raii::Pipeline> graphicsPipelineWrapper = createInfo.m_vulkanDevice->GetHandle().createGraphicsPipeline(
        nullptr, pipelineCreateInfo.get<vk::GraphicsPipelineCreateInfo>());

    if (graphicsPipelineWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanGraphicsPipeline* instance = Photon::AllocateObject<VulkanGraphicsPipeline>(inOutCreateParams);
    instance->m_handle = std::move(graphicsPipelineWrapper.value);
    instance->m_pipelineLayout = pipelineLayout;
    instance->m_vertexInputState = vertexInputState;
    instance->m_shaderPipeline = std::move(createInfo.m_shaderPipeline);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

VulkanPipelineVertexInputState* VulkanGraphicsPipeline::GetVertexInputState() const {
    return m_vertexInputState;
}

const VulkanShaderPipeline& VulkanGraphicsPipeline::GetShaderPipeline() const {
    return m_shaderPipeline;
}

bool VulkanGraphicsPipeline::TryGatherDynamicRenderingInfo(VulkanDevice *vulkanDevice, const std::vector<VulkanRHLFormat> &colorAttachments,
    VulkanRHLFormat depthAttachment, VulkanDynamicRenderingInfo& outInfo) {

    outInfo.m_colorFormats.reserve(colorAttachments.size());

    for (VulkanRHLFormat colorAttachmentFormat : colorAttachments) {
        const VulkanRHLFormatInfo& colorAttachmentFormatInfo =
            vulkanDevice->QueryTextureFormatInfo(colorAttachmentFormat, VulkanRHLTextureUsage::RenderTarget);

        if (!colorAttachmentFormatInfo.CheckCompatible(VulkanRHLFormatFeatures::RenderTarget))
            return false;

        outInfo.m_colorFormats.emplace_back(colorAttachmentFormatInfo.m_nativeFormat);
    }

    const VulkanRHLFormatInfo& depthAttachmentFormatInfo = vulkanDevice->QueryTextureFormatInfo(depthAttachment, VulkanRHLTextureUsage::DepthStencilTarget);
    if (!depthAttachmentFormatInfo.CheckCompatible(VulkanRHLFormatFeatures::DepthStencilTarget))
        return false;

    outInfo.m_vulkanCreateInfo.colorAttachmentCount = outInfo.m_colorFormats.size();
    outInfo.m_vulkanCreateInfo.pColorAttachmentFormats = outInfo.m_colorFormats.data();
    outInfo.m_vulkanCreateInfo.depthAttachmentFormat = depthAttachmentFormatInfo.m_nativeFormat;
    return true;
}
