#pragma once

#include "VulkanPipelineStateBlueprint.h"
#include "VulkanRHLCommandWorkContext.h"
#include "ObjectDelegate.h"
#include "IVulkanPipelineStateProperty.h"

class VulkanCommandBuffer;
class VulkanDevice;

template<std::derived_from<VulkanPipelineStateBlueprint> TPipelineBlueprint>
class VulkanPipelineState {
public:
    virtual ~VulkanPipelineState() {
        InvalidateLastCommitBuffer();
    }

    explicit VulkanPipelineState(VulkanDevice* vulkanDevice)
    : m_vulkanDevice(vulkanDevice) {}

    void Commit(VulkanRHLCommandWorkContext* workContext) {
        VulkanCommandBuffer* commitBuffer = workContext->GetCommandBuffer();
        if (commitBuffer != m_lastCommitBuffer) {
            InvalidateLastCommitBuffer();
            commitBuffer->m_onReset += &m_onCommandBufferResetDelegate;
            m_lastCommitBuffer = commitBuffer;
            InvalidatePropertiesDirtyFlag();
        }

        CommitInternal(workContext);
    }

    void Invalidate() {
        InvalidateLastCommitBuffer();
    }

    virtual void Reset() = 0;

protected:
    VulkanDevice* m_vulkanDevice;
    TPipelineBlueprint m_pipelineBlueprint;

    VulkanCommandBuffer* m_lastCommitBuffer = nullptr;

    virtual void CommitInternal(VulkanRHLCommandWorkContext* workContext) = 0;
    virtual void InvalidatePropertiesDirtyFlag() = 0;

private:
    ObjectDelegate<VulkanPipelineState> m_onCommandBufferResetDelegate{ this, &VulkanPipelineState::OnCommandBufferReset };

    void OnCommandBufferReset() {
        InvalidatePropertiesDirtyFlag();
    }

    void InvalidateLastCommitBuffer() {
        if (m_lastCommitBuffer != nullptr)
            m_lastCommitBuffer->m_onReset-= &m_onCommandBufferResetDelegate;

        m_lastCommitBuffer = nullptr;
    }
};