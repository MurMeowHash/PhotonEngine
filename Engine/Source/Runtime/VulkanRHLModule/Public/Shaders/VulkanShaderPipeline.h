#pragma once

#include <vector>
#include <unordered_map>
#include "VulkanRHLShader.h"
#include "VulkanDefinitions.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include <Resources/VulkanRHLFormat.h>

class VulkanDevice;

struct VulkanShaderPipelineCreateInfo {
    VulkanDevice* m_vulkanDevice;
    VulkanRHLVertexShader* m_vertexShader;
    VulkanRHLFragmentShader* m_fragmentShader;
};

class VulkanShaderPipeline {
public:
    VulkanShaderPipeline() = default;
    explicit VulkanShaderPipeline(const VulkanShaderPipelineCreateInfo& createInfo);
    [[nodiscard]] const std::vector<vk::PipelineShaderStageCreateInfo>& GetShaderStageCreateInfo() const;
    [[nodiscard]] bool ValidateVertexAttribute(VulkanRHLShaderSemantic semantic, VulkanRHLFormat vertexInputFormat) const;
    [[nodiscard]] uint32_t GetVertexAttributeLocation(VulkanRHLShaderSemantic semantic) const;
    [[nodiscard]] const std::unordered_map<VulkanRHLShaderSemantic, VulkanShaderVertexAttribute>& GetVertexAttributes() const;
    [[nodiscard]] const VulkanDescriptorSetLayoutList& GetDescriptorSetLayoutList() const;
    [[nodiscard]] bool TryGetShader(VulkanRHLShaderStage shaderStage, VulkanRHLShader*& outShader) const;
    [[nodiscard]] const std::vector<VulkanRHLShader*>& GetShaderList() const;
private:
    VulkanDevice* m_vulkanDevice = nullptr;
    std::vector<VulkanRHLShader*> m_shaders{};

    std::vector<vk::PipelineShaderStageCreateInfo> m_shaderStageCreateInfo{};
    std::unordered_map<VulkanRHLShaderSemantic, VulkanShaderVertexAttribute> m_filteredVertexAttributes{};
    VulkanDescriptorSetLayoutList m_descriptorSetLayoutList{};

    void GatherPipelineShadersData(VulkanRHLVertexShader* vertexShader, VulkanRHLFragmentShader* fragmentShader);
    void GatherVertexAttributeData();

    static vk::PipelineShaderStageCreateInfo GetShaderTagetPipelineInfo(VulkanRHLShader* rhlShader);
};