#pragma once

#include <cstdint>
#include <glm/glm.hpp>

namespace RenderTargetConfiguration {
    inline constexpr uint64_t k_renderTargetMaxUnusedTicks = 3ull;
    inline constexpr glm::vec4 k_defaultColorClearValue = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    inline constexpr float k_defaultDepthClearValue = 1.0f;
};
