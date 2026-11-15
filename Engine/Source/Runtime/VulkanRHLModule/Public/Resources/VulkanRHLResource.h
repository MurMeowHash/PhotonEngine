#pragma once

#include "VulkanDefinitions.h"

class VulkanRHLResource {
public:
    virtual ~VulkanRHLResource() = default;
};

class VulkanRHLViewableResource : public VulkanRHLResource {
public:
    virtual void TrackUniformPipelineUsage(VulkanRHLPipelineUsage uniformPipelineUsage);
    [[nodiscard]] VulkanRHLPipelineUsage GetUniformPipelineUsage() const;
protected:
    VulkanRHLPipelineUsage m_uniformPipelineUsage = VulkanRHLPipelineUsage::None;

    [[nodiscard]] bool IsInUniformPipelineUsage() const {
        return m_uniformPipelineUsage != VulkanRHLPipelineUsage::None;
    }
};