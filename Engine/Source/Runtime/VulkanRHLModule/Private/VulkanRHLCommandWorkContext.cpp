#include "../Public/VulkanRHLCommandWorkContext.h"
#include "VulkanDynamicRHL.h"

using Photon::Vulkan::g_vulkanDynamicRHL;

Photon::Result VulkanRHLCommandWorkContext::InitializeContext(VulkanRHLPipeline pipeline) {
    if (g_vulkanDynamicRHL == nullptr)
        return Photon::Result::UnknownFailure;

    VulkanQueue* queue;
    if (!g_vulkanDynamicRHL->GetVulkanDevice()->TryGetQueue(pipeline, queue))
        return Photon::Result::UnknownFailure;

    m_contextPipeline = pipeline;
    Initialize(queue, g_vulkanDynamicRHL->GetVulkanDevice());
    return Photon::Result::Success;
}

void VulkanRHLCommandWorkContext::ResetGlobalUniformBuffers() {
    m_globalUniformBuffers.fill(nullptr);
}

VulkanRHLPipeline VulkanRHLCommandWorkContext::GetRHLPipeline() const {
    return m_contextPipeline;
}

Photon::Result VulkanRHLCommandWorkContext::Execute() {
    AddSyncEvent(VulkanWorkSyncEvent(StaticDelegate(
        [device = m_vulkanDevice, contextDescriptorSetAllocator = m_descriptorSetAllocator]() {
            PoolAllocation<VulkanTemporaryDescriptorSetAllocator*> returnedAllocator = contextDescriptorSetAllocator;
            device->GetTemporaryDescriptorSetAllocatorPool()->Return(returnedAllocator);
    })));

    m_descriptorSetAllocator.Invalidate();

    VulkanWorkSubmitInfo submitInfo;
    Photon::Result packResult = PackWorkBatches(submitInfo);
    if (packResult != Photon::Result::Success)
        return packResult;

    return m_workQueue->SubmitWorkBatches(std::move(submitInfo));
}

void VulkanRHLCommandWorkContext::BeginTransition(const VulkanRHLPendingTransition& pendingTransition) {
    if (!pendingTransition.IsCrossPipeline())
        return;

    ProcessTransition(pendingTransition, false, true);
    AddSignalSemaphore(pendingTransition.GetTransitionSemaphore());
}

void VulkanRHLCommandWorkContext::EndTransition(const VulkanRHLPendingTransition &pendingTransition) {
    if (!pendingTransition.IsCrossPipeline())
        return;

    ProcessTransition(pendingTransition, true, false);
    AddWaitSemaphore(pendingTransition.GetTransitionSemaphore(), vk::PipelineStageFlagBits2::eAllCommands);
}

void VulkanRHLCommandWorkContext::ExecMonoTransition(const VulkanRHLPendingTransition &pendingTransition) {
    if (pendingTransition.IsCrossPipeline())
        return;

    ProcessTransition(pendingTransition, false, false);
}

VulkanTemporaryDescriptorSetAllocator* VulkanRHLCommandWorkContext::GetDescriptorSetAllocator() {
    if (!m_descriptorSetAllocator.IsValid())
        m_descriptorSetAllocator = m_vulkanDevice->GetTemporaryDescriptorSetAllocatorPool()->Pop();

    return m_descriptorSetAllocator.m_object.m_handle;
}

void VulkanRHLCommandWorkContext::SetGlobalUniformBuffer(VulkanRHLUniformBuffer *rhlUniformBuffer) {
    uint32_t globalSlot = rhlUniformBuffer->GetLayout()->m_globalSlot;
    assert(globalSlot != UINT32_MAX && globalSlot < m_globalUniformBuffers.size());
    m_globalUniformBuffers[globalSlot] = rhlUniformBuffer;
}

VulkanTransitionScope VulkanRHLCommandWorkContext::CreateResourcePipelineTransitionScope(const VulkanTransitionTranslateData &scopeData,
    uint32_t queueFamily, bool ignoreStageAccess) {
    VulkanTransitionScope transitionScope{};
    transitionScope.m_pipelineStage = ignoreStageAccess ? vk::PipelineStageFlagBits2::eNone : scopeData.m_pipelineStage;
    transitionScope.m_access = ignoreStageAccess ? vk::AccessFlagBits2::eNone : scopeData.m_access;
    transitionScope.m_imageLayout = scopeData.m_imageLayout;
    transitionScope.m_queueFamily = queueFamily;
    return transitionScope;
}

void VulkanRHLCommandWorkContext::ProcessTransition(const VulkanRHLPendingTransition &pendingTransition, bool ignoreSrcStageAccess, bool ignoreDestStageAccess) {
    VulkanPipelineBarrier barrier{};

    const uint32_t srcQueueFamily = pendingTransition.GetSrcQueueFamily();
    const uint32_t dstQueueFamily = pendingTransition.GetDestQueueFamily();

    for (const VulkanImagePendingTransition& imagePendingTransition : pendingTransition.GetImagePendingTransitions()) {
        if (imagePendingTransition.m_rhlTexture->GetUniformPipelineUsage() == imagePendingTransition.m_dstScope.m_pipelineUsage)
            continue;

        VulkanTransitionScope srcPipelineScope = CreateResourcePipelineTransitionScope(imagePendingTransition.m_srcScope.m_vulkanScope,
            srcQueueFamily, ignoreSrcStageAccess);

        VulkanTransitionScope dstPipelineScope = CreateResourcePipelineTransitionScope(imagePendingTransition.m_dstScope.m_vulkanScope,
            dstQueueFamily, ignoreDestStageAccess);

        barrier.TransitionImage(imagePendingTransition.m_rhlTexture, srcPipelineScope, dstPipelineScope);
        imagePendingTransition.m_rhlTexture->TrackUniformPipelineUsage(imagePendingTransition.m_dstScope.m_pipelineUsage);
    }

    VulkanCommandBuffer* cmdBuffer = GetCommandBuffer();
    cmdBuffer->ExecutePipelineBarrier(std::move(barrier));
}
