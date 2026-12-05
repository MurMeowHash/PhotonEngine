#pragma once

#include "Resources/VulkanRHLTexture.h"
#include "Pooling/Pools.h"
#include "Allocator.h"

class RenderTargetPool;
class VulkanDynamicRHL;

class RenderTargetDescriptor : public CacheDescriptorImmutable {
protected:
    void GenerateIdentifier(CacheHasher &hasher) const override;

public:
    RenderTargetDescriptor() = default;
    RenderTargetDescriptor(
        VulkanRHLTextureType type,
        VulkanRHLFormat format,
        VulkanRHLTextureUsage usage,
        glm::u32vec3 extent,
        uint32_t mipCount,
        uint32_t layersCount,
        VulkanRHLPipelineUsage initialPipelineUsage
        );
private:
    VulkanRHLTextureType m_type{};
    VulkanRHLFormat m_format{};
    VulkanRHLTextureUsage m_usage{};
    glm::u32vec3 m_extent{};
    uint32_t m_mipCount{};
    uint32_t m_layersCount{};
    VulkanRHLPipelineUsage m_initialPipelineUsage{};

    friend class RenderTargetPool;
};

class RenderTargetPool final : public CachePoolShrinkable<VulkanRHLTexture, RenderTargetDescriptor, PageAllocator,
                                                    PageAllocatorCreateInfo::WithPageSize(sizeof(VulkanRHLTexture) * 4ull).KeepEmptyPages()> {
protected:
    VulkanRHLTexture* CreateObject(const RenderTargetDescriptor &desc, InOutCreateParams<Photon::Result> *inOutCreateParams) override;
public:
    RenderTargetPool();

private:
    VulkanDynamicRHL* m_dynamicRHL;
};

namespace RenderPipeline {
    inline RenderTargetPool* g_renderTargetPool = nullptr;
}
