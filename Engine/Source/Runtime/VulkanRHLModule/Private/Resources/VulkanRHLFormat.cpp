#include "../../Public/Resources/VulkanRHLFormat.h"
#include <array>

namespace VulkanRHL {
    std::array<VulkanRHLStaticFormatInfo, VulkanRHLFormat::F_Count> g_rhlStaticFormatInfo = {
        VulkanRHLStaticFormatInfo(0, VulkanRHLNumericType::Undefined, 0u), // FE_None
        VulkanRHLStaticFormatInfo(4, VulkanRHLNumericType::Float, 4u), // FE_B8G8R8A8_Srgb
        VulkanRHLStaticFormatInfo(2, VulkanRHLNumericType::Float, 8u), // FE_R32G32_Float
        VulkanRHLStaticFormatInfo(3, VulkanRHLNumericType::Float, 12u), // FE_R32G32B32_Float
        VulkanRHLStaticFormatInfo(4, VulkanRHLNumericType::Float, 4u), // FE_R8G8B8A8_Srgb
        VulkanRHLStaticFormatInfo(4, VulkanRHLNumericType::Float, 4u), // FE_R8G8B8A8_UNorm
        VulkanRHLStaticFormatInfo(1, VulkanRHLNumericType::Float, 0u, VulkanRHLFormatFeatures::DepthStencilTarget), // FI_DepthOnly
    };
}

namespace Vulkan {
    std::array<std::vector<vk::Format>, VulkanRHLFormat::F_Count> g_vulkanFormatMapPriorityList = {
        std::vector{vk::Format::eUndefined}, // FE_None
        std::vector{vk::Format::eB8G8R8A8Srgb}, // FE_B8G8R8A8_Srgb
        std::vector{vk::Format::eR32G32Sfloat}, // FE_R32G32_Float
        std::vector{vk::Format::eR32G32B32Sfloat}, // FE_R32G32B32_Float
        std::vector{vk::Format::eR8G8B8A8Srgb}, // FE_R8G8B8A8_Srgb
        std::vector{vk::Format::eR8G8B8A8Unorm}, // FE_R8G8B8A8_UNorm
        std::vector{vk::Format::eD32Sfloat, vk::Format::eX8D24UnormPack32, vk::Format::eD16Unorm}, // FI_DepthOnly
    };
}