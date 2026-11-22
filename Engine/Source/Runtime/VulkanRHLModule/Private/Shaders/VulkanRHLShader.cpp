#include "../../Public/Shaders/VulkanRHLShader.h"
#include "VulkanUtils.h"
#include "Device/VulkanDevice.h"
#include "Shaders/VulkanShaderReflectModule.h"
#include "CoreUtils.h"
#include "Resources/ShaderUniformStruct.h"
#include <algorithm>
#include <string>

void VulkanRHLShaderResourceTable::Reserve(uint32_t resourceCount) {
    m_resources.reserve(resourceCount);
    m_resourceNameToIndexMap.reserve(resourceCount);
}

uint32_t VulkanRHLShaderResourceTable::AddResourceBinding(std::string_view resourceName,
    const VulkanRHLUniformBufferLayout* boundBufferLayout, const VulkanRHLShaderBinding &binding) {
    auto resourceIndexIterator = m_resourceNameToIndexMap.find(resourceName);
    if (resourceIndexIterator == m_resourceNameToIndexMap.end()) {
        m_resources.emplace_back(std::vector<VulkanRHLShaderBinding>{}, boundBufferLayout);
        resourceIndexIterator = m_resourceNameToIndexMap.emplace(std::string(resourceName), m_resources.size() - 1).first;
    }

    m_resources[resourceIndexIterator->second].m_bindings.emplace_back(binding);
    return resourceIndexIterator->second;
}

vk::ShaderModule VulkanRHLShader::GetHandle() const {
    return *m_handle;
}

const VulkanShaderMetaData & VulkanRHLShader::GetMetaData() const {
    return m_metaData;
}

vk::ShaderStageFlagBits VulkanRHLShader::GetVulkanShaderStage() const {
    return m_vulkanShaderStage;
}

VulkanRHLShaderStage VulkanRHLShader::GetShaderStage() const {
    return m_shaderStage;
}

const char * VulkanRHLShader::GetEntryName() const {
    return m_entryName;
}

VulkanDescriptorSetLayout* VulkanRHLShader::GetDescriptorSetLayout() const {
    return m_descriptorSetLayout;
}

uint32_t VulkanRHLShader::ResolveBindingIndex(std::string_view bindingName) const {
    auto resourceInterfaceIndexIterator = m_metaData.m_resources.m_resourceNameToDescriptionMap.find(bindingName);
    return resourceInterfaceIndexIterator == m_metaData.m_resources.m_resourceNameToDescriptionMap.end()
        ? UINT32_MAX
        : m_metaData.m_resources.m_resourceInterfaces[resourceInterfaceIndexIterator->second].m_bindingIndex;
}

Photon::Result VulkanRHLShader::CreateInternal(const VulkanRHLShaderCreateInfo &createInfo) {
    VulkanReflectionResult reflectionResult{};
    VALIDATE_PHOTON_RESULT(ProcessReflection(createInfo.m_spirVCode.GetDefaultView(), createInfo.m_shaderStage, reflectionResult))

    m_resourceTable.Reserve(reflectionResult.m_shaderMetaData.m_resources.m_resourceInterfaces.size());
    m_globalSlots.reserve(reflectionResult.m_shaderMetaData.m_resources.m_resourceInterfaces.size());
    for (const VulkanShaderResourceInterface& resourceInterface : reflectionResult.m_shaderMetaData.m_resources.m_resourceInterfaces) {
        Vulkan::UniformResourceName uniformResourceName = Vulkan::ParseUniformResourceName(resourceInterface.m_resourceName);
        const VulkanRHLUniformBufferLayout* uniformBufferLayout = FIND_UNIFORM_STRUCT(uniformResourceName.m_resourceName);
        std::string_view resourceName = uniformResourceName.m_resourceName;
        uint32_t resourceIndexListIndex = UINT32_MAX;
        VulkanRHLShaderBindingType rhlBindingType = Vulkan::TranslateVulkanDescriptorTypeToRHL(resourceInterface.m_resourceType);
        if (uniformBufferLayout == nullptr) {
            resourceName = resourceInterface.m_resourceName;
        }
        else if (uniformResourceName.m_memberName.empty()) {
            assert(rhlBindingType == VulkanRHLShaderBindingType::UniformBuffer);
        }
        else {
            [[maybe_unused]] const bool isMemberFound = uniformBufferLayout->TryFindResourceIndexListIndex(uniformResourceName.m_memberName, resourceIndexListIndex);
            assert(isMemberFound && Vulkan::CheckBindingTypeCorrespondsUniformResourceType(rhlBindingType,
                uniformBufferLayout->GetResourceMember(resourceIndexListIndex).m_type));
        }

        uint32_t resourceIndex = m_resourceTable.AddResourceBinding(resourceName, uniformBufferLayout, {
            resourceInterface.m_bindingIndex,
            resourceIndexListIndex,
            rhlBindingType
        });

        const bool isGlobalSlotRegistered = std::ranges::any_of(m_globalSlots, [resourceIndex](const VulkanShaderGlobalSlotEntry& slotEntry) {
            return slotEntry.m_resourceIndex == resourceIndex;
        });

        if (uniformBufferLayout != nullptr && uniformBufferLayout->HasGlobalSlot() && !isGlobalSlotRegistered)
            m_globalSlots.emplace_back(uniformBufferLayout->m_globalSlot, resourceIndex);
    }

    vk::ShaderModuleCreateInfo shaderModuleCreateInfo;
    shaderModuleCreateInfo.codeSize = reflectionResult.m_spirVView.GetCodeSize();
    shaderModuleCreateInfo.pCode = reflectionResult.m_spirVView.GetCode();
    vk::ResultValue<vk::raii::ShaderModule> shaderModuleWrapper = createInfo.m_vulkanDevice->GetHandle().createShaderModule(shaderModuleCreateInfo);
    if (shaderModuleWrapper.result != vk::Result::eSuccess)
        return Photon::Result::UnknownFailure;

    m_handle = std::move(shaderModuleWrapper.value);
    m_shaderStage = createInfo.m_shaderStage;
    m_entryName = createInfo.m_shaderEntryName;
    m_vulkanShaderStage = Photon::Vulkan::RHLToVulkanShaderStage(createInfo.m_shaderStage);
    m_metaData = std::move(reflectionResult.m_shaderMetaData);
    m_descriptorSetLayout = createInfo.m_vulkanDevice->GetDescriptorSetLayout({createInfo.m_shaderStage, m_metaData.m_resources.m_resourceInterfaces});
    return Photon::Result::Success;
}

Photon::Result VulkanRHLShader::ProcessReflection(const VulkanSpirVView& srcSpirVView, VulkanRHLShaderStage shaderStage,
    VulkanReflectionResult &outReflectionResult) {
    VulkanShaderReflectModuleCreateInfo createInfo{srcSpirVView};
    InOutCreateParams<Photon::Result> inOut{};
    std::unique_ptr<VulkanShaderReflectModule> shaderReflectModule = std::unique_ptr<VulkanShaderReflectModule>(VulkanShaderReflectModule::Create(createInfo, &inOut));
    VALIDATE_PHOTON_RESULT(inOut.m_result)

    VulkanShaderMetaData shaderMetaData{};
    VALIDATE_PHOTON_RESULT(shaderReflectModule->ReflectInputVariables(shaderMetaData.m_vertexAttributes));

    std::vector<SpvReflectDescriptorSet*> shaderDescriptorSets{};
    VALIDATE_PHOTON_RESULT(shaderReflectModule->ReflectDescriptorSets(shaderDescriptorSets))

    uint32_t setIndex = static_cast<uint32_t>(shaderStage);
    uint32_t bindingIndex = 0;
    for (SpvReflectDescriptorSet* shaderDescriptorSet : shaderDescriptorSets) {
        shaderReflectModule->ChangeDescriptorSetIndex(shaderDescriptorSet, setIndex);

        for (uint32_t i = 0; i < shaderDescriptorSet->binding_count; i++) {
            SpvReflectDescriptorBinding* binding = shaderDescriptorSet->bindings[i];
            shaderReflectModule->ChangeDescriptorBindingIndex(binding, bindingIndex, setIndex);

            vk::DescriptorType resourceType = static_cast<vk::DescriptorType>(binding->descriptor_type);
            shaderMetaData.m_resources.m_resourceInterfaces.emplace_back(binding->name, resourceType, bindingIndex, binding->count);
            uint32_t lastResourceInterfaceIndex = shaderMetaData.m_resources.m_resourceInterfaces.size() - 1;
            shaderMetaData.m_resources.m_resourceNameToDescriptionMap.emplace(
                shaderMetaData.m_resources.m_resourceInterfaces[lastResourceInterfaceIndex].m_resourceName,
                lastResourceInterfaceIndex
                );
            ++bindingIndex;
        }
    }

    outReflectionResult.m_spirVView = shaderReflectModule->GetReflectionSpirVView();
    outReflectionResult.m_shaderMetaData = std::move(shaderMetaData);
    outReflectionResult.m_shaderReflectModule = std::move(shaderReflectModule);
    return Photon::Result::Success;
}

VulkanRHLVertexShader* VulkanRHLVertexShader::Create(const VulkanRHLTypedShaderCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLShaderCreateInfo shaderCreateInfo{
        createInfo.m_vulkanDevice,
        createInfo.m_spirVCode,
        VulkanRHLShaderStage::Vertex,
        createInfo.m_shaderEntryName
    };

    return VulkanRHLShader::Create<VulkanRHLVertexShader>(shaderCreateInfo, inOutCreateParams);
}

VulkanRHLFragmentShader* VulkanRHLFragmentShader::Create(const VulkanRHLTypedShaderCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLShaderCreateInfo shaderCreateInfo{
        createInfo.m_vulkanDevice,
        createInfo.m_spirVCode,
        VulkanRHLShaderStage::Fragment,
        createInfo.m_shaderEntryName
    };

    return VulkanRHLShader::Create<VulkanRHLFragmentShader>(shaderCreateInfo, inOutCreateParams);
}
