#include "../../../Public/PipelineState/GFX/VulkanViewportPipelineStateProperty.h"
#include "VulkanRHLCommandWorkContext.h"
#include "CommandBuffers/VulkanCommandBuffer.h"

void VulkanViewportPipelineStateProperty::Record(VulkanPipelineStateRecordContext &recordContext) {
    if (m_isDirty) {
        recordContext.m_workContext->GetCommandBuffer()->GetHandle().setViewportWithCount(m_property);
        m_isDirty = false;
    }
}

void VulkanViewportPipelineStateProperty::InjectProperties() { }
