#include "../../Public/Pipelines/VulkanPipeline.h"
#include "Device/VulkanDevice.h"

vk::Pipeline VulkanPipeline::GetHandle() const {
    return *m_handle;
}

VulkanPipelineLayout* VulkanPipeline::GetPipelineLayout() const {
    return m_pipelineLayout;
}