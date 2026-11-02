#include "../../Public/Descriptors/VulkanDescriptorSet.h"
#include "VulkanUtils.h"
#include "Device/VulkanDevice.h"
#include <algorithm>

size_t VulkanDescriptorSetLayoutDescriptor::GetIdentifier() const {
    return m_descHash;
}

VulkanDescriptorSetLayoutDescriptor::VulkanDescriptorSetLayoutDescriptor(VulkanRHLShaderStage shaderStage,
    const std::vector<VulkanShaderResourceInterface> &resourceInterfaces)
: m_shaderStage(shaderStage), m_resourceInterfaces(resourceInterfaces) {
    GenerateDescHash();
}

VulkanRHLShaderStage VulkanDescriptorSetLayoutDescriptor::GetShaderStage() const {
    return m_shaderStage;
}

const std::vector<VulkanShaderResourceInterface> & VulkanDescriptorSetLayoutDescriptor::GetResourceInterfaces() const {
    return m_resourceInterfaces;
}

bool VulkanDescriptorSetLayoutDescriptor::operator==(const VulkanDescriptorSetLayoutDescriptor &other) const {
    if (m_descHash != other.m_descHash || m_shaderStage != other.m_shaderStage
        || m_resourceInterfaces.size() != other.m_resourceInterfaces.size())
        return false;

    return std::ranges::equal(m_resourceInterfaces, other.m_resourceInterfaces,
        [](const VulkanShaderResourceInterface& lhs, const VulkanShaderResourceInterface& rhs) {
            return lhs.m_resourceType == rhs.m_resourceType
                && lhs.m_bindingIndex == rhs.m_bindingIndex
                && lhs.m_bindingsCount == rhs.m_bindingsCount;
        });
}

void VulkanDescriptorSetLayoutDescriptor::GenerateDescHash() {
    size_t seed = 0;

    auto hashCombine = [&seed](size_t value) {
        seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    };

    hashCombine(std::hash<VulkanRHLShaderStage>{}(m_shaderStage));
    hashCombine(std::hash<size_t>{}(m_resourceInterfaces.size()));
    for (const VulkanShaderResourceInterface& resourceInterface : m_resourceInterfaces) {
        hashCombine(std::hash<vk::DescriptorType>{}(resourceInterface.m_resourceType));
        hashCombine(std::hash<uint32_t>{}(resourceInterface.m_bindingIndex));
        hashCombine(std::hash<uint32_t>{}(resourceInterface.m_bindingsCount));
    }

    m_descHash = seed;
}

VulkanDescriptorSetLayout* VulkanDescriptorSetLayout::Create(const VulkanDescriptorSetLayoutCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    std::vector<vk::DescriptorSetLayoutBinding> bindings{};
    bindings.reserve(createInfo.m_descriptor->GetResourceInterfaces().size());

    for (const VulkanShaderResourceInterface& resourceInterface : createInfo.m_descriptor->GetResourceInterfaces()) {
        bindings.emplace_back(resourceInterface.m_bindingIndex, resourceInterface.m_resourceType,
            resourceInterface.m_bindingsCount, Photon::Vulkan::RHLToVulkanShaderStage(createInfo.m_descriptor->GetShaderStage()));
    }

    vk::DescriptorSetLayoutCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.bindingCount = bindings.size();
    vulkanCreateInfo.pBindings = bindings.data();

    vk::ResultValue<vk::raii::DescriptorSetLayout> descriptorSetLayoutWrapper =
        createInfo.m_vulkanDevice->GetHandle().createDescriptorSetLayout(vulkanCreateInfo);

    if (descriptorSetLayoutWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanDescriptorSetLayout* instance = Photon::AllocateObject<VulkanDescriptorSetLayout>(inOutCreateParams);
    instance->m_handle = std::move(descriptorSetLayoutWrapper.value);
    instance->m_bindingTypesHandle = VulkanDescriptorBindingTypesHandle(createInfo.m_descriptor->GetResourceInterfaces());
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::DescriptorSetLayout VulkanDescriptorSetLayout::GetHandle() const {
    return m_handle;
}

const VulkanDescriptorBindingTypesHandle& VulkanDescriptorSetLayout::GetBindingTypesHandle() const {
    return m_bindingTypesHandle;
}

VulkanDescriptorSetLayout* VulkanDescriptorSetLayoutCache::CreateBlueprint(const VulkanDescriptorSetLayoutDescriptor &desc, void *allocatedMemory) {
    VulkanDescriptorSetLayoutCreateInfo createInfo{};
    createInfo.m_vulkanDevice = m_vulkanDevice;
    createInfo.m_descriptor = &desc;
    InOutCreateParams<Photon::Result> inOut{};
    inOut.m_preAllocatedMemory = allocatedMemory;
    return VulkanDescriptorSetLayout::Create(createInfo, &inOut);
}

VulkanDescriptorSetLayoutCache* VulkanDescriptorSetLayoutCache::Create(const VulkanDescriptorSetLayoutCacheCreateInfo &createInfo,
                                                                       InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanDescriptorSetLayoutCache* instance = Photon::AllocateObject<VulkanDescriptorSetLayoutCache>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}
