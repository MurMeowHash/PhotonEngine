#include "../../Public/Descriptors/VulkanDescriptorBindingType.h"

VulkanDescriptorBindingTypesHandle::VulkanDescriptorBindingTypesHandle(const std::vector<vk::DescriptorPoolSize> &descriptorPoolSizes)
: m_descriptorPoolSizes(descriptorPoolSizes) {
    GenerateRawHandle(descriptorPoolSizes);
}

const std::vector<vk::DescriptorPoolSize>& VulkanDescriptorBindingTypesHandle::GetDescriptorPoolSizes() const {
    return m_descriptorPoolSizes;
}

void VulkanDescriptorBindingTypesHandle::GenerateRawHandle(const std::vector<vk::DescriptorPoolSize>& descriptorBindingInfo) {
    uint64_t rawHandle = 0;
    bool hasDescriptors = false;
    for (const vk::DescriptorPoolSize& descriptorPoolSize : descriptorBindingInfo) {
        if (descriptorPoolSize.descriptorCount == 0)
            continue;

        uint64_t entryHash = (static_cast<uint64_t>(static_cast<uint32_t>(descriptorPoolSize.type)) << 32)
            | descriptorPoolSize.descriptorCount;
        entryHash += 0x9E3779B97F4A7C15ull;
        entryHash = (entryHash ^ (entryHash >> 30)) * 0xBF58476D1CE4E5B9ull;
        entryHash = (entryHash ^ (entryHash >> 27)) * 0x94D049BB133111EBull;
        entryHash ^= entryHash >> 31;

        rawHandle += entryHash;
        hasDescriptors = true;
    }

    if (!hasDescriptors)
        return;

    m_raw = rawHandle == 0 ? 1 : rawHandle;
}

bool VulkanDescriptorBindingTypesHandle::IsValid() const {
    return m_raw != 0;
}

bool VulkanDescriptorBindingTypesHandle::operator==(const VulkanDescriptorBindingTypesHandle &other) const {
    return m_raw == other.m_raw;
}

std::strong_ordering VulkanDescriptorBindingTypesHandle::operator<=>(const VulkanDescriptorBindingTypesHandle &other) const {
    return m_raw <=> other.m_raw;
}
