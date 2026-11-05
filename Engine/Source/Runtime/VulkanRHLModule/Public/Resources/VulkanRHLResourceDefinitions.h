#pragma once

#include <cstdint>

#define VULKAN_RHL_MAX_GLOBAL_UNIFORM_BINDINGS 255

enum class VulkanRHLBufferUpdateFrequency {
    None = 0,
    Static = 1,
    Volatile = 2,
};

enum class VulkanRHLBufferUsage : uint32_t {
    None = 0,
    VertexBuffer = 1 << 0,
    IndexBuffer = 1 << 1,
    UniformBuffer = 1 << 2,

    All = VertexBuffer | IndexBuffer | UniformBuffer
};

struct VulkanRHLUniformBufferLayout {
    uint32_t m_constantBufferSize;
    uint32_t m_globalSlot;
};