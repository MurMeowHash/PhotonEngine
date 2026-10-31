#pragma once

#include <vulkan/vulkan.hpp>
#include <compare>
#include <functional>
#include <vector>

class VulkanDescriptorBindingTypesHandle {
public:
    explicit VulkanDescriptorBindingTypesHandle(const std::vector<vk::DescriptorPoolSize>& descriptorPoolSizes);

    [[nodiscard]] bool IsValid() const;
    [[nodiscard]] const std::vector<vk::DescriptorPoolSize>& GetDescriptorPoolSizes() const;

    bool operator==(const VulkanDescriptorBindingTypesHandle& other) const;
    std::strong_ordering operator<=>(const VulkanDescriptorBindingTypesHandle& other) const;
private:
    friend struct std::hash<VulkanDescriptorBindingTypesHandle>;

    uint64_t m_raw{};
    std::vector<vk::DescriptorPoolSize> m_descriptorPoolSizes;

    void GenerateRawHandle(const std::vector<vk::DescriptorPoolSize>& descriptorBindingInfo);
};

template<>
struct std::hash<VulkanDescriptorBindingTypesHandle> {
    size_t operator()(const VulkanDescriptorBindingTypesHandle& handle) const noexcept {
        return static_cast<size_t>(handle.m_raw);
    }
};