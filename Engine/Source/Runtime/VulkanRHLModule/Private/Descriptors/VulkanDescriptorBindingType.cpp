#include "../../Public/Descriptors/VulkanDescriptorBindingType.h"
#include <map>
#include "VulkanUtils.h"

VulkanDescriptorBindingTypesHandle::VulkanDescriptorBindingTypesHandle(const std::vector<VulkanShaderResourceInterface>& shaderResourceInterfaces) {
    m_descriptorPoolSizes.reserve(shaderResourceInterfaces.size());
    std::map<vk::DescriptorType, uint32_t> descriptorPoolSizesAccessMap{};

    for (const VulkanShaderResourceInterface& shaderResourceInterface : shaderResourceInterfaces) {
        auto descriptorPoolSizeAccessIterator = descriptorPoolSizesAccessMap.find(shaderResourceInterface.m_resourceType);
        if (descriptorPoolSizeAccessIterator == descriptorPoolSizesAccessMap.end()) {
            m_descriptorPoolSizes.emplace_back(shaderResourceInterface.m_resourceType, 1);
            descriptorPoolSizesAccessMap.emplace(shaderResourceInterface.m_resourceType, m_descriptorPoolSizes.size() - 1);
            continue;
        }

        ++m_descriptorPoolSizes[descriptorPoolSizeAccessIterator->second].descriptorCount;
    }

    GenerateRawHandle();
}

const std::vector<vk::DescriptorPoolSize>& VulkanDescriptorBindingTypesHandle::GetDescriptorPoolSizes() const {
    return m_descriptorPoolSizes;
}

void VulkanDescriptorBindingTypesHandle::GenerateRawHandle() {
    uint64_t rawHandle = 0;
    bool hasDescriptors = false;
    for (const vk::DescriptorPoolSize& descriptorPoolSize : m_descriptorPoolSizes) {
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
