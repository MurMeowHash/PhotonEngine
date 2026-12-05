#include "../Public/RenderSceneTargets.h"
#include "CoreGlobals.h"
#include "RenderTargetPool.h"

using Photon::Core::Flags::operator|;

namespace RenderPipeline {
    const std::array<RenderSceneTargetStaticInfo, RenderSceneTargetType::RST_Count> k_rstStaticInfo = {
        RenderSceneTargetStaticInfo(
            VulkanRHLTextureType::T_2D,
            VulkanRHLTextureUsage::RenderTarget | VulkanRHLTextureUsage::Sampled,
            1,
            1,
            VulkanRHLPipelineUsage::RenderTarget
            ), // RST_Color
        RenderSceneTargetStaticInfo(
            VulkanRHLTextureType::T_2D,
            VulkanRHLTextureUsage::DepthStencilTarget,
            1,
            1,
            VulkanRHLPipelineUsage::DepthTarget
            ) // RST_Depth,
    };
}

RenderSceneTargets::~RenderSceneTargets() {
    for (RenderSceneTarget& rct : m_renderTargets) {
        if (rct.m_targetSource == RenderSceneTargetSource::Pool)
            RenderPipeline::g_renderTargetPool->Return(rct.m_pooledTarget);
    }
}

RenderSceneTargets::RenderSceneTargets(const RenderSceneTargetsCreateInfo &createInfo) {
    RenderSceneTargetsConfiguration rstCfg{};
    rstCfg.m_extent = createInfo.m_extent;

    for (uint32_t rst = 0u; rst < RenderSceneTargetType::RST_Count; rst++) {
        RenderSceneTargetType rstType = static_cast<RenderSceneTargetType>(rst);

        if (createInfo.m_externalTargets[rst] != nullptr)
            m_renderTargets[rst] = RenderSceneTarget::CreateExternalTarget(createInfo.m_externalTargets[rst]);

        rstCfg.m_rstDynamicInfo[rst].m_rhlFormat = RenderPipeline::DeduceRSTFormat(rstType, createInfo.m_settings);
        rstCfg.m_rstDynamicInfo[rst].m_clearValue = RenderPipeline::CreateRSTClearValue(rstType);
    }

    m_rstConfiguration = rstCfg;
}

VulkanRHLTexture* RenderSceneTargets::GetRenderSceneTarget(RenderSceneTargetType rstType) {
    assert(rstType < m_renderTargets.size());

    if (m_renderTargets[rstType].IsEmpty()) {
        const RenderSceneTargetStaticInfo& rstStaticInfo = RenderPipeline::k_rstStaticInfo[rstType];
        const RenderSceneTargetDynamicInfo& rstDynamicInfo = m_rstConfiguration.m_rstDynamicInfo[rstType];

        RenderTargetDescriptor descriptor(
            rstStaticInfo.m_rhlType,
            rstDynamicInfo.m_rhlFormat,
            rstStaticInfo.m_rhlUsage,
            glm::u32vec3(m_rstConfiguration.m_extent, 1),
            rstStaticInfo.m_mipsCount,
            rstStaticInfo.m_layersCount,
            rstStaticInfo.m_rhlInitialPipelineUsage
        );

        m_renderTargets[rstType] = RenderSceneTarget::CreatePooledTarget(RenderPipeline::g_renderTargetPool->Pop(descriptor));
    }

    return m_renderTargets[rstType].GetRHLTexture();
}

VulkanRHLClearValue RenderSceneTargets::GetTargetClearValue(RenderSceneTargetType rstType) const {
    assert(rstType < m_rstConfiguration.m_rstDynamicInfo.size());
    return m_rstConfiguration.m_rstDynamicInfo[rstType].m_clearValue;
}
