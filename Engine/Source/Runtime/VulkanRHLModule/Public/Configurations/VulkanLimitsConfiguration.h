#pragma once

#include <cstdint>

namespace Photon::Vulkan::LimitsConfiguration {
    inline constexpr uint32_t g_maxGlobalUniformBuffersSlots = 255u;
    inline constexpr uint32_t g_maxMipMaps = 16u;
    inline constexpr uint32_t g_maxPendingResourceWrites = 8u;
    inline constexpr uint32_t g_maxVertexStreams = 16u;
}