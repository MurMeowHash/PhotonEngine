#pragma once

#include <cstdint>
#include "VulkanDefinitions.h"
#include <array>
#include <spirv_reflect.h>
#include <stdexcept>

enum VulkanRHLShaderFormat : uint32_t {
    SF_Undefined = 0,
    SF_RG_Float = 1,
    SF_RGB_Float = 2,

    SF_Count = 3,
};

struct VulkanRHLShaderFormatStaticInfo {
    uint8_t m_channelsCount;
    VulkanRHLNumericType m_channelsType;
};

namespace VulkanRHL {
    extern std::array<VulkanRHLShaderFormatStaticInfo, VulkanRHLShaderFormat::SF_Count> g_rhlStaticShaderFormatInfo;
}

namespace Vulkan {
    inline VulkanRHLShaderFormat TranslateSPVReflectFormatToRHL(SpvReflectFormat spvReflectFormat) {
        switch (spvReflectFormat) {
            case SPV_REFLECT_FORMAT_R32G32_SFLOAT:
                return VulkanRHLShaderFormat::SF_RG_Float;
            case SPV_REFLECT_FORMAT_R32G32B32_SFLOAT:
                return VulkanRHLShaderFormat::SF_RGB_Float;
            default:
                throw std::runtime_error("");
        }
    }
}