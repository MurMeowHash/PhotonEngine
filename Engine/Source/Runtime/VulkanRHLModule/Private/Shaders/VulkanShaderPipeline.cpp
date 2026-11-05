#include "../../Public/Shaders/VulkanShaderPipeline.h"
#include "Device/VulkanDevice.h"

#define ADD_PIPELINE_SHADER(shaderStageCreateInfo, descriptorSetLayoutList, shaders, rhlShader)                         \
    if(rhlShader != nullptr) {                                                                                          \
        shaderStageCreateInfo.emplace_back(GetShaderTagetPipelineInfo(rhlShader));                                      \
        descriptorSetLayoutList.SetDescriptorSet(rhlShader->GetShaderStage(), rhlShader->GetDescriptorSetLayout());     \
        shaders[rhlShader->GetShaderStage()] = rhlShader;                                                               \
    }

VulkanShaderPipeline::VulkanShaderPipeline(const VulkanShaderPipelineCreateInfo &createInfo)
: m_vulkanDevice(createInfo.m_vulkanDevice) {
    GatherPipelineShadersData(createInfo.m_vertexShader, createInfo.m_fragmentShader);
    GatherVertexAttributeData();
}

const std::vector<vk::PipelineShaderStageCreateInfo>& VulkanShaderPipeline::GetShaderStageCreateInfo() const {
    return m_shaderStageCreateInfo;
}

const std::unordered_map<VulkanRHLShaderSemantic, VulkanShaderVertexAttribute>& VulkanShaderPipeline::GetVertexAttributes() const {
    return m_filteredVertexAttributes;
}

const VulkanDescriptorSetLayoutList& VulkanShaderPipeline::GetDescriptorSetLayoutList() const {
    return m_descriptorSetLayoutList;
}

bool VulkanShaderPipeline::TryGetShader(VulkanRHLShaderStage shaderStage, VulkanRHLShader *&outShader) const {
    if (m_shaders[shaderStage] == nullptr)
        return false;

    outShader = m_shaders[shaderStage];
    return true;
}

bool VulkanShaderPipeline::ValidateVertexAttribute(VulkanRHLShaderSemantic semantic, VulkanRHLFormat vertexInputFormat) const {
    auto vertexAttributeIterator = m_filteredVertexAttributes.find(semantic);
    if (vertexAttributeIterator == m_filteredVertexAttributes.end())
        return false;

    return IsRHLFormatCompatibleWithShader(vertexInputFormat, vertexAttributeIterator->second.m_format);
}

uint32_t VulkanShaderPipeline::GetVertexAttributeLocation(VulkanRHLShaderSemantic semantic) const {
    auto vertexAttributeIterator = m_filteredVertexAttributes.find(semantic);
    if (vertexAttributeIterator == m_filteredVertexAttributes.end())
        return 0u;

    return vertexAttributeIterator->second.m_location;
}

void VulkanShaderPipeline::GatherPipelineShadersData(VulkanRHLVertexShader* vertexShader, VulkanRHLFragmentShader* fragmentShader) {
    m_shaderStageCreateInfo.clear();
    m_shaderStageCreateInfo.reserve(VulkanRHLShaderStage::GFXStagesCount);
    m_descriptorSetLayoutList.SetShaderStageCount(VulkanRHLShaderStage::GFXStagesCount);
    m_shaders.resize(VulkanRHLShaderStage::GFXStagesCount, nullptr);

    ADD_PIPELINE_SHADER(m_shaderStageCreateInfo, m_descriptorSetLayoutList, m_shaders, vertexShader)
    ADD_PIPELINE_SHADER(m_shaderStageCreateInfo, m_descriptorSetLayoutList, m_shaders, fragmentShader)

    m_descriptorSetLayoutList.ForEach(
        StaticDelegate<VulkanRHLShaderStage, VulkanDescriptorSetLayout*&>(
            [this, vulkanDevice = m_vulkanDevice](VulkanRHLShaderStage shaderStage, VulkanDescriptorSetLayout*& layout) {
            if (layout == nullptr) {
                layout = vulkanDevice->GetDescriptorSetLayout({shaderStage, {}});
                m_descriptorSetLayoutList.MarkEmptySlot(shaderStage);
            }
        }));
}

void VulkanShaderPipeline::GatherVertexAttributeData() {
    VulkanRHLVertexShader* vertexShader = static_cast<VulkanRHLVertexShader*>(m_shaders[VulkanRHLShaderStage::Vertex]);
    assert(vertexShader != nullptr);

    m_filteredVertexAttributes.reserve(vertexShader->GetMetaData().m_vertexAttributes.size());
    for (const VulkanShaderVertexAttribute& vertexAttribute : vertexShader->GetMetaData().m_vertexAttributes) {
        if (!vertexAttribute.m_semantic.IsValid())
            continue;

        m_filteredVertexAttributes.emplace(vertexAttribute.m_semantic, vertexAttribute);
    }
}

vk::PipelineShaderStageCreateInfo VulkanShaderPipeline::GetShaderTagetPipelineInfo(VulkanRHLShader *rhlShader) {
    return vk::PipelineShaderStageCreateInfo({}, rhlShader->GetVulkanShaderStage(), rhlShader->GetHandle(), rhlShader->GetEntryName());
}

bool VulkanShaderPipeline::IsRHLFormatCompatibleWithShader(VulkanRHLFormat rhlFormat, VulkanRHLShaderFormat shaderFormat) {
    switch (shaderFormat) {
        case VulkanRHLShaderFormat::R32G32_Float:
            return rhlFormat == VulkanRHLFormat::R32G32_Float;
        case VulkanRHLShaderFormat::R32G32B32_Float:
            return rhlFormat == VulkanRHLFormat::R32G32B32_Float;
        default:
            return false;
    }
}