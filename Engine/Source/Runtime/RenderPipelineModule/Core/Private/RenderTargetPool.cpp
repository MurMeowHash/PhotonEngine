#include "../Public/RenderTargetPool.h"
#include "Configurations/RenderTargetConfiguration.h"
#include "RenderCoreCommon.h"

void RenderTargetDescriptor::GenerateIdentifier(CacheHasher &hasher) const {
    hasher
    .Combine(m_type)
    .Combine(m_format)
    .Combine(m_usage)
    .Combine(m_extent.x)
    .Combine(m_extent.y)
    .Combine(m_extent.z)
    .Combine(m_mipCount)
    .Combine(m_layersCount)
    .Combine(m_initialPipelineUsage);
}

RenderTargetDescriptor::RenderTargetDescriptor(VulkanRHLTextureType type, VulkanRHLFormat format,
    VulkanRHLTextureUsage usage, glm::u32vec3 extent, uint32_t mipCount, uint32_t layersCount,
    VulkanRHLPipelineUsage initialPipelineUsage)
: m_type(type), m_format(format), m_usage(usage), m_extent(extent), m_mipCount(mipCount), m_layersCount(layersCount),
m_initialPipelineUsage(initialPipelineUsage) { }

VulkanRHLTexture* RenderTargetPool::CreateObject(const RenderTargetDescriptor &desc,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    RHLTextureCreateInfo texCreateInfo{
        desc.m_type,
        desc.m_format,
        desc.m_usage,
        desc.m_extent,
        desc.m_mipCount,
        desc.m_layersCount,
        desc.m_initialPipelineUsage
    };
    return m_dynamicRHL->CreateRHLTexture(texCreateInfo, inOutCreateParams);
}

RenderTargetPool::RenderTargetPool()
: CachePoolShrinkable(PoolLimits::Unlimited(), PoolShrinkPolicy::WithDeltaStamp(RenderTargetConfiguration::k_renderTargetMaxUnusedTicks)) {
    m_dynamicRHL = GET_DYNAMIC_RHL();
}

