#pragma once

#include <cstdint>

namespace Photon::Vulkan::LimitsConfiguration {
    inline constexpr uint32_t g_maxGlobalUniformBuffersSlots = 255;
    inline constexpr uint32_t g_maxMipMaps = 16;
    inline constexpr uint32_t g_maxPendingResourceWrites = 8;
}