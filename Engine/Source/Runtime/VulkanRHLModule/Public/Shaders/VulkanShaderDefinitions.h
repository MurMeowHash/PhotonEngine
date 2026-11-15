#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>
#include <vulkan/vulkan.hpp>
#include <string>
#include <string_view>
#include <unordered_map>
#include "VulkanRHLShaderFormat.h"

enum class VulkanRHLShaderSemanticType {
    Undefined = 0,
    Position = 1,
    TexCoord = 2,
    Color = 3,
};

enum VulkanRHLShaderStage : uint32_t {
    Vertex = 0u,
    Fragment = 1u,

    GFXStagesCount = 2u
};

enum class VulkanRHLShaderBindingType : uint32_t {
    None = 0u,
    UniformBuffer = 1u,
    Sampler = 2u,
    Texture = 3u,
};

struct VulkanRHLShaderSemantic {
    VulkanRHLShaderSemanticType m_semanticType;
    uint32_t m_semanticIndex;

    [[nodiscard]] bool IsValid() const {
        return m_semanticType != VulkanRHLShaderSemanticType::Undefined;
    }

    auto operator<=>(const VulkanRHLShaderSemantic&) const = default;
    bool operator==(const VulkanRHLShaderSemantic&) const = default;
};

template<>
struct std::hash<VulkanRHLShaderSemantic> {
    size_t operator()(const VulkanRHLShaderSemantic& semantic) const noexcept {
        size_t seed = std::hash<VulkanRHLShaderSemanticType>{}(semantic.m_semanticType);
        seed ^= std::hash<uint32_t>{}(semantic.m_semanticIndex) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        return seed;
    }
};

struct VulkanShaderVertexAttribute {
    VulkanRHLShaderSemantic m_semantic;
    uint32_t m_location;
    VulkanRHLShaderFormat m_format;
};

struct VulkanShaderResourceInterface {
    std::string m_resourceName;
    vk::DescriptorType m_resourceType;
    uint32_t m_bindingIndex;
    uint32_t m_bindingsCount;
};

struct VulkanShaderResources {
    struct ResourceNameHasher {
        using is_transparent = void;

        size_t operator()(std::string_view resourceName) const noexcept {
            return std::hash<std::string_view>{}(resourceName);
        }
    };

    std::vector<VulkanShaderResourceInterface> m_resourceInterfaces;
    std::unordered_map<std::string, uint32_t, ResourceNameHasher, std::equal_to<>> m_resourceNameToDescriptionMap;
};

struct VulkanShaderMetaData {
    std::vector<VulkanShaderVertexAttribute> m_vertexAttributes;
    VulkanShaderResources m_resources;
};