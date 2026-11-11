#include "../../Public/Resources/VulkanRHLResource.h"
#include "Synchronization/VulkanPipelineBarrier.h"

void VulkanRHLResource::TrackUniformPipelineUsage(VulkanRHLPipelineUsage uniformPipelineUsage) {
    assert(uniformPipelineUsage != VulkanRHLPipelineUsage::AutoUniform);
    m_uniformPipelineUsage = uniformPipelineUsage;
}

VulkanRHLPipelineUsage VulkanRHLResource::GetUniformPipelineUsage() const {
    return m_uniformPipelineUsage;
}
