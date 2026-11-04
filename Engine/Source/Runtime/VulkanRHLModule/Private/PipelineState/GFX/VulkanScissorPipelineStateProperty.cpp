#include "../../../Public/PipelineState/GFX/VulkanScissorPipelineStateProperty.h"

#include "VulkanRHLCommandWorkContext.h"
#include "CommandBuffers/VulkanCommandBuffer.h"

void VulkanScissorPipelineStateProperty::Record(VulkanPipelineStateRecordContext &recordContext) {
    if (m_isDirty) {
        recordContext.m_workContext->GetCommandBuffer()->GetHandle().setScissorWithCount(m_property);
        m_isDirty = false;
    }
}

void VulkanScissorPipelineStateProperty::InjectProperties() { }
