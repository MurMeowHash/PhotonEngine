#include "../../Public/Pipelines/VulkanPipelineLayout.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include "Device/VulkanDevice.h"

VulkanPipelineLayoutDescriptor::VulkanPipelineLayoutDescriptor(const VulkanDescriptorSetLayoutList& descriptorSetLayoutList)
: m_descriptorSetLayoutList(descriptorSetLayoutList) { }

const VulkanDescriptorSetLayoutList& VulkanPipelineLayoutDescriptor::GetDescriptorSetLayoutList() const {
    return m_descriptorSetLayoutList;
}

bool VulkanPipelineLayoutDescriptor::operator==(const VulkanPipelineLayoutDescriptor &other) const {
    return GetIdentifier() == other.GetIdentifier() && m_descriptorSetLayoutList == other.m_descriptorSetLayoutList;
}

void VulkanPipelineLayoutDescriptor::GenerateIdentifier(CacheHasher& hasher) const {
    hasher.Combine(m_descriptorSetLayoutList.GetSize());
    m_descriptorSetLayoutList.ForEach(
        StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout*>(
            [&hasher](VulkanRHLShaderStage, const VulkanDescriptorSetLayout* layout) {
                hasher.Combine(layout);
            }));
}

VulkanPipelineLayout* VulkanPipelineLayout::Create(const VulkanPipelineLayoutCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    const VulkanDescriptorSetLayoutList& descriptorSetLayoutList = createInfo.m_descriptor->GetDescriptorSetLayoutList();

    std::vector<vk::DescriptorSetLayout> vulkanDescriptorSetLayouts{};
    vulkanDescriptorSetLayouts.reserve(descriptorSetLayoutList.GetSize());
    descriptorSetLayoutList.ForEach(
        StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout*>(
            [&vulkanDescriptorSetLayouts](VulkanRHLShaderStage, const VulkanDescriptorSetLayout* layout) {
                vulkanDescriptorSetLayouts.emplace_back(layout->GetHandle());
    }));

    vk::PipelineLayoutCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.setLayoutCount = vulkanDescriptorSetLayouts.size();
    vulkanCreateInfo.pSetLayouts = vulkanDescriptorSetLayouts.data();

    vk::ResultValue<vk::raii::PipelineLayout> pipelineLayoutWrapper =
        createInfo.m_vulkanDevice->GetHandle().createPipelineLayout(vulkanCreateInfo);

    if (pipelineLayoutWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanPipelineLayout* instance = Photon::AllocateObject<VulkanPipelineLayout>(inOutCreateParams);
    instance->m_handle = std::move(pipelineLayoutWrapper.value);
    instance->m_descriptorSetLayoutList = descriptorSetLayoutList;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::PipelineLayout VulkanPipelineLayout::GetHandle() const {
    return m_handle;
}

const VulkanDescriptorSetLayoutList& VulkanPipelineLayout::GetDescriptorSetLayoutList() const {
    return m_descriptorSetLayoutList;
}

VulkanPipelineLayout* VulkanPipelineLayoutCache::CreateCached(const VulkanPipelineLayoutDescriptor &desc, void *allocatedMemory) {
    VulkanPipelineLayoutCreateInfo createInfo{};
    createInfo.m_vulkanDevice = m_vulkanDevice;
    createInfo.m_descriptor = &desc;
    InOutCreateParams<Photon::Result> inOut{};
    inOut.m_preAllocatedMemory = allocatedMemory;
    return VulkanPipelineLayout::Create(createInfo, &inOut);
}

VulkanPipelineLayoutCache* VulkanPipelineLayoutCache::Create(const VulkanPipelineLayoutCacheCreateInfo &createInfo,
                                                             InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanPipelineLayoutCache* instance = Photon::AllocateObject<VulkanPipelineLayoutCache>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}
