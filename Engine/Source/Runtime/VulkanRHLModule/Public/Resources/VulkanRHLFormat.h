#pragma once

#include <cstdint>
#include <array>
#include <vulkan/vulkan.hpp>
#include <vector>
#include "CoreUtils.h"
#include "VulkanDefinitions.h"

#define VULKAN_RHL_FORMAT_FEATURES_COUNT 4

enum VulkanRHLFormat : uint32_t {
    F_None = 0,

    // Explicit formats, up to client to check compatability
    FE_B8G8R8A8_Srgb = 1,
    FE_R32G32_SFloat = 2,
    FE_R32G32B32_SFloat = 3,
    FE_R8G8B8A8_Srgb = 4,
    FE_R8G8B8A8_UNorm = 5,

    // Implicit formats, API chooses the best format device gives
    FI_DepthOnly = 6,

    F_Count = 7,
};

enum class VulkanRHLFormatFeatures : uint32_t {
    None = 0,
    RenderTarget = 1u << 0,
    DepthStencilTarget = 1u << 1,
    VertexInput = 1u << 2,
    ShaderSample = 1u << 3,
};

struct VulkanRHLStaticFormatInfo {
    uint8_t m_channelsCount;
    VulkanRHLNumericType m_channelsType;
    uint32_t m_blockSize;
    VulkanRHLFormatFeatures m_requiredFeatures;
};

struct VulkanRHLFormatInfo {
    const VulkanRHLStaticFormatInfo* m_staticInfo = nullptr;
    vk::Format m_nativeFormat = vk::Format::eUndefined;
    uint32_t m_blockSize{};
    VulkanRHLFormatFeatures m_features = VulkanRHLFormatFeatures::None;
    bool m_supported = false;

    [[nodiscard]] bool CheckCompatible(VulkanRHLFormatFeatures requestedFeatures) const {
        return HAS_ALL_FLAGS(m_features, requestedFeatures);
    }
};

namespace VulkanRHL {
    extern std::array<VulkanRHLStaticFormatInfo, VulkanRHLFormat::F_Count> g_rhlStaticFormatInfo;
}

namespace Vulkan {
    extern std::array<std::vector<vk::Format>, VulkanRHLFormat::F_Count> g_vulkanFormatMapPriorityList;

    [[nodiscard]] inline vk::FormatFeatureFlagBits2 RHLFormatFeatureToVulkan(VulkanRHLFormatFeatures formatFeature) {
        switch (formatFeature) {
            case VulkanRHLFormatFeatures::RenderTarget:
                return vk::FormatFeatureFlagBits2::eColorAttachment;
            case VulkanRHLFormatFeatures::DepthStencilTarget:
                return vk::FormatFeatureFlagBits2::eDepthStencilAttachment;
            case VulkanRHLFormatFeatures::VertexInput:
                return vk::FormatFeatureFlagBits2::eVertexBuffer;
            case VulkanRHLFormatFeatures::ShaderSample:
                return vk::FormatFeatureFlagBits2::eSampledImage;
            default:
                throw std::runtime_error("");
        }
    }
}