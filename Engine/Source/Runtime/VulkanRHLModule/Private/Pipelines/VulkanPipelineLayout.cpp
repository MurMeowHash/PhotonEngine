#include "../../Public/Pipelines/VulkanPipelineLayout.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include "Device/VulkanDevice.h"

size_t VulkanPipelineLayoutDescriptor::GetIdentifier() const {
    return m_descHash;
}

VulkanPipelineLayoutDescriptor::VulkanPipelineLayoutDescriptor(const std::vector<VulkanDescriptorSetLayout*> &descriptorSetLayouts)
: m_descriptorSetLayouts(descriptorSetLayouts) {
    GenerateDescHash();
}

const std::vector<VulkanDescriptorSetLayout*>& VulkanPipelineLayoutDescriptor::GetDescriptorSetLayouts() const {
    return m_descriptorSetLayouts;
}

bool VulkanPipelineLayoutDescriptor::operator==(const VulkanPipelineLayoutDescriptor &other) const {
    return m_descHash == other.m_descHash && m_descriptorSetLayouts == other.m_descriptorSetLayouts;
}

void VulkanPipelineLayoutDescriptor::GenerateDescHash() {
    size_t seed = 0;

    auto hashCombine = [&seed](size_t value) {
        seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    };

    hashCombine(std::hash<size_t>{}(m_descriptorSetLayouts.size()));
    for (VulkanDescriptorSetLayout* descriptorSetLayout : m_descriptorSetLayouts)
        hashCombine(std::hash<VulkanDescriptorSetLayout*>{}(descriptorSetLayout));

    m_descHash = seed;
}

VulkanPipelineLayout* VulkanPipelineLayout::Create(const VulkanPipelineLayoutCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    const std::vector<VulkanDescriptorSetLayout*>& descriptorSetLayouts = createInfo.m_descriptor->GetDescriptorSetLayouts();
    std::vector<vk::DescriptorSetLayout> vulkanDescriptorSetLayouts{};
    vulkanDescriptorSetLayouts.reserve(descriptorSetLayouts.size());
    for (VulkanDescriptorSetLayout* descriptorSetLayout : descriptorSetLayouts)
        vulkanDescriptorSetLayouts.emplace_back(descriptorSetLayout->GetHandle());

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
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::PipelineLayout VulkanPipelineLayout::GetHandle() const {
    return m_handle;
}

VulkanPipelineLayout* VulkanPipelineLayoutCache::CreateBlueprint(const VulkanPipelineLayoutDescriptor &desc, void *allocatedMemory) {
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
