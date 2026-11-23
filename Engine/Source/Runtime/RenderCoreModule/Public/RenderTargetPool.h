#pragma once

#include "Resources/VulkanRHLTexture.h"

class RenderTargetDescriptor : public CacheDescriptorImmutable {
protected:
    void GenerateIdentifier(CacheHasher &hasher) const override;

public:
    RenderTargetDescriptor(
        VulkanRHLTextureType m_type,
        VulkanRHLFormat m_format,
        VulkanRHLTextureUsage m_usage,
        glm::u32vec3 m_extent,
        uint32_t m_mipCount,
        uint32_t m_layersCount,
        VulkanRHLPipelineUsage m_initialPipelineUsage
        );
private:
    VulkanRHLTextureType m_type;
    VulkanRHLFormat m_format;
    VulkanRHLTextureUsage m_usage;
    glm::u32vec3 m_extent;
    uint32_t m_mipCount;
    uint32_t m_layersCount;
    VulkanRHLPipelineUsage m_initialPipelineUsage;
};

class RenderTargetPool {
public:
    VulkanRHLTexture* PopRenderTarget(const RenderTargetDescriptor& desc);
    void ReturnRenderTarget(VulkanRHLTexture* renderTarget);
private:

};
