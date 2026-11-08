#include "../../Public/Shaders/VulkanRHLShaderFormat.h"

namespace VulkanRHL {
    std::array<VulkanRHLShaderFormatStaticInfo, VulkanRHLShaderFormat::SF_Count> g_rhlStaticShaderFormatInfo = {
        VulkanRHLShaderFormatStaticInfo(0, VulkanRHLNumericType::Undefined),
        VulkanRHLShaderFormatStaticInfo(3, VulkanRHLNumericType::Float),
    };
}