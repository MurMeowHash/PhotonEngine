#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>
#include "VulkanRHLFormat.h"
#include "CoreUtils.h"
#include <glm/glm.hpp>

#define VULKAN_RHL_MAX_GLOBAL_UNIFORM_BINDINGS 255

class VulkanRHLTexture;
class VulkanRHLSampler;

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
    Float = 1u,
    Float3 = 2u,
    Float4 = 3u,
    Float4x4 = 4u,
    Texture = 5u,
    Sampler = 6u,
};

struct VulkanRHLUniformBufferMember {
    std::string_view m_name;
    VulkanRHLUniformBufferMemberType m_type;
    uint32_t m_offset;
    uint32_t m_resourceIndexListIndex;
};

namespace VulkanRHL {
    template<typename T>
    [[nodiscard]] constexpr VulkanRHLUniformBufferMemberType DeduceUniformMemberType() {
        if constexpr (std::is_same_v<T, float>)
            return VulkanRHLUniformBufferMemberType::Float;
        else if constexpr (std::is_same_v<T, glm::vec3>)
            return VulkanRHLUniformBufferMemberType::Float3;
        else if constexpr (std::is_same_v<T, glm::vec4>)
            return VulkanRHLUniformBufferMemberType::Float4;
        else if constexpr (std::is_same_v<T, glm::mat4>)
            return VulkanRHLUniformBufferMemberType::Float4x4;
        else if constexpr (std::is_same_v<T, VulkanRHLTexture*>)
            return VulkanRHLUniformBufferMemberType::Texture;
        else if constexpr (std::is_same_v<T, VulkanRHLSampler*>)
            return VulkanRHLUniformBufferMemberType::Sampler;

        return VulkanRHLUniformBufferMemberType::None;
    }
}

struct VulkanRHLUniformBufferLayout {
    uint32_t m_constantBufferSize;
    uint32_t m_globalSlot;
    std::span<const VulkanRHLUniformBufferMember> m_members;
    std::span<const uint32_t> m_resourceIndices;

    uint32_t FindResourceIndex(std::string_view memberName) const {
        for (uint32_t memberIndex = 0u; memberIndex < m_members.size(); memberIndex++) {
            if (m_members[memberIndex].m_name == memberName) {
                return memberIndex;
            }
        }

        return UINT32_MAX;
    }

    bool TryFindResourceIndex(std::string_view memberName, uint32_t& resourceIndex) const {
        resourceIndex = FindResourceIndex(memberName);
        return resourceIndex != UINT32_MAX;
    }

    bool TryFindResourceIndexListIndex(std::string_view memberName, uint32_t& indexListIndex) const {
        uint32_t resourceIndex{};
        if (!TryFindResourceIndex(memberName, resourceIndex))
            return false;

        indexListIndex = GetResourceIndexListIndex(resourceIndex);
        return true;
    }

    [[nodiscard]] VulkanRHLUniformBufferMember GetResourceMember(uint32_t resourceIndexListIndex) const {
        assert(resourceIndexListIndex < m_resourceIndices.size());
        return m_members[m_resourceIndices[resourceIndexListIndex]];
    }

    [[nodiscard]] uint32_t GetResourceIndexListIndex(uint32_t memberIndex) const {
        assert(m_members[memberIndex].m_resourceIndexListIndex != UINT32_MAX);
        return m_members[memberIndex].m_resourceIndexListIndex;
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
