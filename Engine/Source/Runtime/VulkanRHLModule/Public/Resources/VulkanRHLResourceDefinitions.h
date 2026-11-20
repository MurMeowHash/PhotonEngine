#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>
#include "VulkanRHLFormat.h"
#include "CoreUtils.h"

#define VULKAN_RHL_MAX_GLOBAL_UNIFORM_BINDINGS 255

enum class VulkanRHLBufferUpdateFrequency {
    None = 0,
    Static = 1,
    Volatile = 2,
    Dynamic = 3,
};

enum class VulkanRHLBufferUsage : uint32_t {
    None = 0,
    VertexBuffer = 1 << 0,
    IndexBuffer = 1 << 1,
    UniformBuffer = 1 << 2,

    All = VertexBuffer | IndexBuffer | UniformBuffer
};

enum class VulkanRHLUniformBufferMemberType : uint32_t {
    None = 0,
    Texture = 1u,
    Sampler = 2u,
};

struct VulkanRHLUniformBufferResource {
    std::string_view m_name;
    VulkanRHLUniformBufferMemberType m_type;
};

struct VulkanRHLUniformBufferLayout {
    uint32_t m_constantBufferSize;
    uint32_t m_globalSlot;
    std::span<const VulkanRHLUniformBufferResource> m_resources;

    bool TryFindResourceMemberIndex(std::string_view memberName, uint32_t& memberIndex) const {
        for (uint32_t i = 0u; i < m_resources.size(); i++) {
            if (m_resources[i].m_name == memberName) {
                memberIndex = i;
                return true;
            }
        }

        return false;
    }

    [[nodiscard]] bool HasGlobalSlot() const {
        return m_globalSlot != UINT32_MAX;
    }
};

enum class VulkanRHLTextureType : uint32_t {
    None = 0,
    T_2D = 1,
    T_Cube = 2,
};

enum class VulkanRHLTextureUsage : uint32_t {
    None = 0,
    RenderTarget = 1u << 0,
    DepthStencilTarget = 1u << 1,
    Sampled = 1u << 2,
};

enum class VulkanResourceTilingType : uint32_t {
    Linear = static_cast<uint32_t>(vk::ImageTiling::eLinear),
    Optimal = static_cast<uint32_t>(vk::ImageTiling::eOptimal),
};

struct VulkanTransitionTranslateData {
    vk::PipelineStageFlags2 m_pipelineStage;
    vk::AccessFlags2 m_access;
    vk::ImageLayout m_imageLayout;
};

struct VulkanTransitionScope {
    vk::PipelineStageFlags2 m_pipelineStage;
    vk::AccessFlags2 m_access;
    uint32_t m_queueFamily;
    vk::ImageLayout m_imageLayout;

    VulkanTransitionScope() = default;
    VulkanTransitionScope(vk::PipelineStageFlags2 pipelineStage, vk::AccessFlags2 access, uint32_t queueFamily = vk::QueueFamilyIgnored,
        vk::ImageLayout imageLayout = vk::ImageLayout::eUndefined) : m_pipelineStage(pipelineStage), m_access(access),
    m_queueFamily(queueFamily), m_imageLayout(imageLayout) {}

    explicit VulkanTransitionScope(const VulkanTransitionTranslateData& translateData, uint32_t queueFamily = vk::QueueFamilyIgnored)
    : m_pipelineStage(translateData.m_pipelineStage), m_access(translateData.m_access), m_queueFamily(queueFamily),
    m_imageLayout(translateData.m_imageLayout) { }
};

enum class VulkanRHLSampleFilter : uint32_t {
    Point = 0,
    Bilinear = 1,
    Trilinear = 2,
};

enum class VulkanRHLSampleAddressMode : uint32_t {
    Repeat = 0,
    ClampToEdge = 1,
};
