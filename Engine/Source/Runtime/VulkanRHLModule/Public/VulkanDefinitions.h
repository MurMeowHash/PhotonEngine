#pragma once

#include <cstdint>

#define VULKAN_MAX_VERTEX_STREAMS 16

enum class VulkanRHLVertexInputRate {
    PerVertex = 0,
    PerInstance = 1,
};

enum class VulkanRHLNumericType : uint8_t {
    Undefined = 0,
    Integer = 1,
    Float = 2,
};