#include "../../Public/Descriptors/VulkanDescriptorSet.h"
#include "VulkanUtils.h"
#include "Device/VulkanDevice.h"
#include <algorithm>

#define FOR_EACH(Layouts, Action)                                                                   \
    for (uint32_t shaderStage = 0; shaderStage < Layouts.size(); shaderStage++)                     \
        Action(static_cast<VulkanRHLShaderStage>(shaderStage), Layouts[shaderStage]);

VulkanDescriptorSetLayoutDescriptor::VulkanDescriptorSetLayoutDescriptor(VulkanRHLShaderStage shaderStage,
    const std::vector<VulkanShaderResourceInterface> &resourceInterfaces)
: m_shaderStage(shaderStage), m_resourceInterfaces(resourceInterfaces) { }

VulkanRHLShaderStage VulkanDescriptorSetLayoutDescriptor::GetShaderStage() const {
    return m_shaderStage;
}

const std::vector<VulkanShaderResourceInterface> & VulkanDescriptorSetLayoutDescriptor::GetResourceInterfaces() const {
    return m_resourceInterfaces;
}

bool VulkanDescriptorSetLayoutDescriptor::operator==(const VulkanDescriptorSetLayoutDescriptor &other) const {
    if (GetIdentifier() != other.GetIdentifier() || m_shaderStage != other.m_shaderStage
        || m_resourceInterfaces.size() != other.m_resourceInterfaces.size())
        return false;

    return std::ranges::equal(m_resourceInterfaces, other.m_resourceInterfaces,
        [](const VulkanShaderResourceInterface& lhs, const VulkanShaderResourceInterface& rhs) {
            return lhs.m_resourceType == rhs.m_resourceType
                && lhs.m_bindingIndex == rhs.m_bindingIndex
                && lhs.m_bindingsCount == rhs.m_bindingsCount;
        });
}

void VulkanDescriptorSetLayoutDescriptor::GenerateIdentifier(CacheHasher& hasher) const {
    hasher.Combine(m_shaderStage);
    hasher.Combine(m_resourceInterfaces.size());
    for (const VulkanShaderResourceInterface& resourceInterface : m_resourceInterfaces) {
        hasher.Combine(resourceInterface.m_resourceType)
            .Combine(resourceInterface.m_bindingIndex)
            .Combine(resourceInterface.m_bindingsCount);
    }
}

VulkanDescriptorSetLayout* VulkanDescriptorSetLayout::Create(const VulkanDescriptorSetLayoutCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    std::vector<vk::DescriptorSetLayoutBinding> bindings{};
    bindings.reserve(createInfo.m_descriptor->GetResourceInterfaces().size());
    uint32_t bufferBindingsCount{}, imageBindingsCount{};

    for (const VulkanShaderResourceInterface& resourceInterface : createInfo.m_descriptor->GetResourceInterfaces()) {
        bindings.emplace_back(resourceInterface.m_bindingIndex, resourceInterface.m_resourceType,
            resourceInterface.m_bindingsCount, Photon::Vulkan::RHLToVulkanShaderStage(createInfo.m_descriptor->GetShaderStage()));

        if (Vulkan::IsDescriptorBuffer(resourceInterface.m_resourceType))
            ++bufferBindingsCount;
        else if (Vulkan::IsDescriptorImage(resourceInterface.m_resourceType))
            ++imageBindingsCount;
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
    instance->m_bindingsCount = bindings.size();
    instance->m_bufferBindingsCount = bufferBindingsCount;
    instance->m_imageBindingsCount = imageBindingsCount;
    instance->m_bindings = std::move(bindings);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::DescriptorSetLayout VulkanDescriptorSetLayout::GetHandle() const {
    return m_handle;
}

const VulkanDescriptorBindingTypesHandle& VulkanDescriptorSetLayout::GetBindingTypesHandle() const {
    return m_bindingTypesHandle;
}

uint32_t VulkanDescriptorSetLayout::GetBindingsCount() const {
    return m_bindingsCount;
}

uint32_t VulkanDescriptorSetLayout::GetBufferBindingsCount() const {
    return m_bufferBindingsCount;
}

uint32_t VulkanDescriptorSetLayout::GetImageBindingsCount() const {
    return m_imageBindingsCount;
}

const std::vector<vk::DescriptorSetLayoutBinding>& VulkanDescriptorSetLayout::GetBindings() const {
    return m_bindings;
}

VulkanDescriptorSetLayout* VulkanDescriptorSetLayoutCache::CreateCached(const VulkanDescriptorSetLayoutDescriptor &desc, void *allocatedMemory) {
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

void VulkanDescriptorSetLayoutList::SetShaderStageCount(uint32_t shaderStageCount) {
    m_layouts.resize(shaderStageCount, nullptr);
}

void VulkanDescriptorSetLayoutList::SetDescriptorSet(VulkanRHLShaderStage shaderStage, VulkanDescriptorSetLayout *descriptorSetLayout) {
    assert(shaderStage < m_layouts.size());
    m_layouts[shaderStage] = descriptorSetLayout;
}

void VulkanDescriptorSetLayoutList::MarkEmptySlot(VulkanRHLShaderStage shaderStage) {
    m_emptySlotMask |= 1 << shaderStage;
}

bool VulkanDescriptorSetLayoutList::IsSlotEmpty(VulkanRHLShaderStage shaderStage) const {
    return m_emptySlotMask & 1 << shaderStage;
}

void VulkanDescriptorSetLayoutList::ForEach(const StaticDelegate<VulkanRHLShaderStage, VulkanDescriptorSetLayout *&>&action) {
    FOR_EACH(m_layouts, action)
}

void VulkanDescriptorSetLayoutList::ForEach(const StaticDelegate<VulkanRHLShaderStage, const VulkanDescriptorSetLayout *> &action) const {
    FOR_EACH(m_layouts, action)
}

uint32_t VulkanDescriptorSetLayoutList::GetSize() const {
    return m_layouts.size();
}

bool VulkanDescriptorSetLayoutList::operator==(const VulkanDescriptorSetLayoutList &other) const {
    return m_layouts == other.m_layouts;
}
