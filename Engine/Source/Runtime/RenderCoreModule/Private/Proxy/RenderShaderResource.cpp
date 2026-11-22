#include "../../Public/Proxy/RenderShaderResource.h"
#include "RenderCoreCommon.h"
#include "Resources/VulkanRHLTexture.h"
#include "CoreUtils.h"

using Photon::Core::Flags::operator|;

RenderTextureBakeData::RenderTextureBakeData(const RenderTextureBakeDataCreateInfo &createInfo) {
    m_shape = createInfo.m_textureDescription->m_shape;
    m_rhlFormat = RenderCore::ConstructRHLFormat(createInfo.m_textureDescription->m_sourceFormat, createInfo.m_textureDescription->m_useSrgb);
    m_extent = glm::u32vec3(createInfo.m_textureDescription->m_extent, 1u);
    m_mipsCount = createInfo.m_textureDescription->m_mipsCount;

    if (RenderCore::UsesImplicitLayersCount(createInfo.m_textureDescription->m_shape))
        m_layersCount = RenderCore::DeriveLayersCount(createInfo.m_textureDescription->m_shape);
    else
        m_layersCount = createInfo.m_textureDescription->m_layersCount;

    assert(m_mipsCount >= 1u && m_mipsCount <= Photon::Vulkan::LimitsConfiguration::g_maxMipMaps);

    std::span<const RenderTextureSubresource> subresourceView = createInfo.m_textureDescription->m_subresourceView;
    assert(subresourceView.size() == static_cast<size_t>(m_mipsCount) * m_layersCount);

    std::array<uint64_t, Photon::Vulkan::LimitsConfiguration::g_maxMipMaps> mipSizes{};
    for (uint32_t mip = 0u; mip < m_mipsCount; mip++) {
        mipSizes[mip] = VulkanRHL::CalcTextureMipSize(m_extent, mip, VulkanRHL::g_rhlStaticFormatInfo[m_rhlFormat].m_blockSize);
        m_mipTexelData[mip].resize(mipSizes[mip] * m_layersCount);
    }

    for (const RenderTextureSubresource& subresource : subresourceView) {
        assert(subresource.m_mip < m_mipsCount && subresource.m_layer < m_layersCount);
        const uint64_t mipSize = mipSizes[subresource.m_mip];
        assert(subresource.m_subresourceData.size() == mipSize);

        std::memcpy(
            m_mipTexelData[subresource.m_mip].data() + mipSize * subresource.m_layer,
            subresource.m_subresourceData.data(),
            mipSize
            );
    }
}

RenderTexture::~RenderTexture() {
    delete m_rhlTexture;
}

Photon::Result RenderTexture::CreateInternal(const RenderTextureInternalCreateInfo &createInfo) {
    VulkanDynamicRHL* dynamicRHL = GET_DYNAMIC_RHL();

    RHLTextureCreateInfo textureCreateInfo{
        static_cast<VulkanRHLTextureType>(createInfo.m_shape),
        createInfo.m_rhlFormat,
        VulkanRHLTextureUsage::Sampled | createInfo.m_rhlAdditionalTextureUsage,
        createInfo.m_extent,
        createInfo.m_mipsCount,
        createInfo.m_layersCount,
        createInfo.m_initialPipelineUsage
    };
    InOutCreateParams<Photon::Result> textureInOut{};

    m_rhlTexture = dynamicRHL->CreateRHLTexture(textureCreateInfo, &textureInOut);
    VulkanRHLSamplerDescriptor samplerDescriptor(
        static_cast<VulkanRHLSampleFilter>(createInfo.m_sampleDescription.m_filter),
        static_cast<VulkanRHLSampleAddressMode>(createInfo.m_sampleDescription.m_addressU),
        static_cast<VulkanRHLSampleAddressMode>(createInfo.m_sampleDescription.m_addressV),
        static_cast<VulkanRHLSampleAddressMode>(createInfo.m_sampleDescription.m_addressW)
    );
    m_rhlSampler = dynamicRHL->PoolRHLSampler(samplerDescriptor);
    return textureInOut.m_result;
}

RenderBakedTexture* RenderBakedTexture::Create(const RenderBakedTextureCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLCommandBufferImmediate* rhlCommandBuffer = GET_COMMAND_BUFFER_IMMEDIATE();

    const uint32_t mipsCount = createInfo.m_textureBakeData->GetMipsCount();
    const uint32_t layersCount = createInfo.m_textureBakeData->GetLayersCount();

    RenderTextureInternalCreateInfo internalCreateInfo{
        createInfo.m_textureBakeData->GetShape(),
        createInfo.m_textureBakeData->GetRHLFormat(),
        createInfo.m_textureBakeData->GetExtent(),
        mipsCount,
        layersCount,
        VulkanRHLTextureUsage::None,
        VulkanRHLPipelineUsage::GFXShaderRead,
        createInfo.m_sampleDescription
    };
    InOutCreateParams<Photon::Result> internalInOut{};

    RenderBakedTexture* instance = RenderTexture::Create<RenderBakedTexture>(internalCreateInfo, &internalInOut);
    if (internalInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(internalInOut.m_result, inOutCreateParams);
        delete instance;
        return nullptr;
    }

    VulkanRHLTextureWriteInfo writeInfo{0, mipsCount, 0, layersCount};
    VulkanRHLTextureWrite textureWrite = rhlCommandBuffer->BeginWriteTexture(instance->m_rhlTexture, writeInfo);
    for (uint32_t mip = 0u; mip < textureWrite.m_mipsCount; mip++) {
        const std::vector<std::byte>& mipSrcTexelData = createInfo.m_textureBakeData->GetMipTexelData(mip);
        std::memcpy(textureWrite.m_mipWriteResults[mip].m_writeDest, mipSrcTexelData.data(), mipSrcTexelData.size());
    }
    rhlCommandBuffer->EndWriteTexture(instance->m_rhlTexture, writeInfo);
    return instance;
}
