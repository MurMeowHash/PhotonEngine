#pragma once

#include <vulkan/vulkan.hpp>
#include <compare>
#include <functional>
#include <vector>
#include "Shaders/VulkanShaderDefinitions.h"

class VulkanDescriptorBindingTypesHandle {
public:
    VulkanDescriptorBindingTypesHandle() = default;
    explicit VulkanDescriptorBindingTypesHandle(const std::vector<VulkanShaderResourceInterface>& shaderResourceInterfaces);

    [[nodiscard]] bool IsValid() const;
    [[nodiscard]] const std::vector<vk::DescriptorPoolSize>& GetDescriptorPoolSizes() const;

    bool operator==(const VulkanDescriptorBindingTypesHandle& other) const;
    std::strong_ordering operator<=>(const VulkanDescriptorBindingTypesHandle& other) const;
private:
    friend struct std::hash<VulkanDescriptorBindingTypesHandle>;

    uint64_t m_raw{};
    std::vector<vk::DescriptorPoolSize> m_descriptorPoolSizes{};

    void GenerateRawHandle();
};

template<>
struct std::hash<VulkanDescriptorBindingTypesHandle> {
    size_t operator()(const VulkanDescriptorBindingTypesHandle& handle) const noexcept {
        return static_cast<size_t>(handle.m_raw);
    }
};