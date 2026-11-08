#include "../../Public/Resources/VulkanRHLFormat.h"
#include <array>

namespace VulkanRHL {
    std::array<VulkanRHLStaticFormatInfo, VulkanRHLFormat::F_Count> g_rhlStaticFormatInfo = {
        VulkanRHLStaticFormatInfo(0, VulkanRHLNumericType::Undefined),
        VulkanRHLStaticFormatInfo(4, VulkanRHLNumericType::Float),
        VulkanRHLStaticFormatInfo(3, VulkanRHLNumericType::Float),
        VulkanRHLStaticFormatInfo(1, VulkanRHLNumericType::Float, VulkanRHLFormatFeatures::DepthStencilTarget),
    };
}

namespace Vulkan {
    std::array<std::vector<vk::Format>, VulkanRHLFormat::F_Count> g_vulkanFormatMapPriorityList = {
        std::vector{vk::Format::eUndefined},
        std::vector{vk::Format::eB8G8R8A8Srgb},
        std::vector{vk::Format::eR32G32B32Sfloat},
        std::vector{vk::Format::eD32Sfloat, vk::Format::eX8D24UnormPack32, vk::Format::eD16Unorm},
    };
}