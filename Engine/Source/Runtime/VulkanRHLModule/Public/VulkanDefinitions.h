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

enum class VulkanRHLPipelineUsage {
    None = 0,
    DontCare = 1,
    AutoUniform = 2,
    RenderTarget = 3,
    Present = 4,
    DepthTarget = 5,
    GFXShaderRead = 6,
};

enum class VulkanRHLPipeline : uint32_t {
    None = 0,
    Graphics = 1u << 0,
    DedicatedCompute = 1u << 1,
    DedicatedTransfer = 1u << 2,
};
