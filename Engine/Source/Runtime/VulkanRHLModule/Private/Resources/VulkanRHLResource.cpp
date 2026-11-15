#include "../../Public/Resources/VulkanRHLResource.h"
#include "Synchronization/VulkanPipelineBarrier.h"

void VulkanRHLViewableResource::TrackUniformPipelineUsage(VulkanRHLPipelineUsage uniformPipelineUsage) {
    assert(uniformPipelineUsage != VulkanRHLPipelineUsage::AutoUniform);
    m_uniformPipelineUsage = uniformPipelineUsage;
}

VulkanRHLPipelineUsage VulkanRHLViewableResource::GetUniformPipelineUsage() const {
    return m_uniformPipelineUsage;
}
