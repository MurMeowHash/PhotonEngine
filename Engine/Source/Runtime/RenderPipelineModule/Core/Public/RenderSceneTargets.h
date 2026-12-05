#pragma once

#include <cstdint>
#include "RenderTargetPool.h"
#include "Resources/VulkanRHLResourceDefinitions.h"
#include <glm/glm.hpp>
#include <array>
#include "Configurations/RenderTargetConfiguration.h"
#include "VulkanRHLGraphicsWorkContext.h"

class VulkanRHLTexture;

enum RenderSceneTargetType : uint32_t {
    RST_Color = 0u,
    RST_Depth = 1u,

    RST_Count = 2u,
};

struct RenderSceneTargetStaticInfo {
    VulkanRHLTextureType m_rhlType;
    VulkanRHLTextureUsage m_rhlUsage;
    uint32_t m_mipsCount;
    uint32_t m_layersCount;
    VulkanRHLPipelineUsage m_rhlInitialPipelineUsage;
};

namespace RenderPipeline {
    extern const std::array<RenderSceneTargetStaticInfo, RenderSceneTargetType::RST_Count> k_rstStaticInfo;
}

enum class RenderSceneTargetSource : uint32_t {
    None = 0u,
    External = 1u,
    Pool = 2u,
};

struct RenderSceneTarget {
    VulkanRHLTexture* m_externalTarget = nullptr;
    CachePoolAllocation<VulkanRHLTexture*, RenderTargetDescriptor> m_pooledTarget;
    RenderSceneTargetSource m_targetSource = RenderSceneTargetSource::None;

    static RenderSceneTarget CreateExternalTarget(VulkanRHLTexture* externalTarget) {
        return RenderSceneTarget(
            externalTarget,
            CachePoolAllocation<VulkanRHLTexture*, RenderTargetDescriptor>::Invalid({}),
            RenderSceneTargetSource::External
            );
    }

    static RenderSceneTarget CreatePooledTarget(const CachePoolAllocation<VulkanRHLTexture*, RenderTargetDescriptor>& pooledTarget) {
        return RenderSceneTarget(
            nullptr,
            pooledTarget,
            RenderSceneTargetSource::Pool
            );
    }

    [[nodiscard]] bool IsEmpty() const {
        return m_targetSource == RenderSceneTargetSource::None;
    }

    [[nodiscard]] VulkanRHLTexture* GetRHLTexture() const {
        assert(!IsEmpty());
        switch (m_targetSource) {
            case RenderSceneTargetSource::External:
                return m_externalTarget;
            case RenderSceneTargetSource::Pool:
                return m_pooledTarget.m_object.m_handle;
            default:
                return nullptr;
        }
    }
};

struct RenderSceneTargetDynamicInfo {
    VulkanRHLFormat m_rhlFormat;
    VulkanRHLClearValue m_clearValue;
};

struct RenderSceneTargetsConfiguration {
    glm::u32vec2 m_extent;
    std::array<RenderSceneTargetDynamicInfo, RenderSceneTargetType::RST_Count> m_rstDynamicInfo;
};

struct RenderSceneTargetsSettings {

};

namespace RenderPipeline {
    [[nodiscard]] inline VulkanRHLFormat DeduceRSTFormat(RenderSceneTargetType rstType, const RenderSceneTargetsSettings& settings) {
        switch (rstType) {
            case RST_Color:
                return VulkanRHLFormat::FE_B8G8R8A8_Srgb;
            case RST_Depth:
                return VulkanRHLFormat::FI_DepthOnly;
            default:
                assert(false);
                return VulkanRHLFormat::F_None;
        }
    }

    [[nodiscard]] inline VulkanRHLClearValue CreateRSTClearValue(RenderSceneTargetType rstType) {
        switch (rstType) {
            case RenderSceneTargetType::RST_Color:
                return VulkanRHLClearValue::CreateColor(RenderTargetConfiguration::k_defaultColorClearValue);
            case RenderSceneTargetType::RST_Depth:
                return VulkanRHLClearValue::CreateDepth(RenderTargetConfiguration::k_defaultDepthClearValue);
            default:
                assert(false);
                return VulkanRHLClearValue{};
        }
    }
}

struct RenderSceneTargetsCreateInfo {
    glm::u32vec2 m_extent;
    std::array<VulkanRHLTexture*, RenderSceneTargetType::RST_Count> m_externalTargets{nullptr};
    RenderSceneTargetsSettings m_settings;

    void AddExternalTarget(RenderSceneTargetType targetType, VulkanRHLTexture* rhlTexture) {
        assert(targetType < m_externalTargets.size());
        m_externalTargets[targetType] = rhlTexture;
    }
};

class RenderSceneTargets {
public:
    ~RenderSceneTargets();
    explicit RenderSceneTargets(const RenderSceneTargetsCreateInfo& createInfo);

    [[nodiscard]] VulkanRHLTexture* GetRenderSceneTarget(RenderSceneTargetType rstType);
    [[nodiscard]] VulkanRHLClearValue GetTargetClearValue(RenderSceneTargetType rstType) const;

private:
    RenderSceneTargetsConfiguration m_rstConfiguration{};
    std::array<RenderSceneTarget, RenderSceneTargetType::RST_Count> m_renderTargets;
};
