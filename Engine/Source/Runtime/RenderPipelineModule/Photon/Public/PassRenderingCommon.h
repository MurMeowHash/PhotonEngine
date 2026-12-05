#pragma once

#include <span>
#include "RenderSceneTargets.h"
#include "Rect.h"
#include <optional>

class VulkanRHLCommandBuffer;
class RenderScene;
class VulkanRHLUniformBuffer;

struct RHLPassBeginAttachmentInfo {
    RenderSceneTargetType m_rstType;
    VulkanRHLAttachmentLoadOp m_loadOp;
};

namespace RenderPipeline::Photon {
    void BeginRasterPass(VulkanRHLCommandBuffer* rhlCommandBuffer, RenderSceneTargets* renderSceneTargets,
        std::span<const RHLPassBeginAttachmentInfo> colorAttachments, const std::optional<RHLPassBeginAttachmentInfo>& depthAttachment,
        UInt32Rect viewRect);
    void EndRasterPass(VulkanRHLCommandBuffer* rhlCommandBuffer);
}
