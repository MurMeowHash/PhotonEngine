#include "../../Public/Resources/VulkanRHLBufferUpdateStrategy.h"
#include "VulkanRHLCommandWorkContext.h"
#include "Device/VulkanDevice.h"
#include "Resources/VulkanBufferAllocator.h"
#include "Resources/VulkanRHLBuffer.h"

void VulkanRHLBufferUpdateStrategy::ClearMemory(VulkanBufferSliceAllocation& bufferSliceAllocation) {
    if (!m_requiresPermanentAllocation)
        return;

    m_vulkanDevice->GetDeferredDeletionQueue()->Enqueue(
        VulkanDDQEntry(StaticDelegate([vulkanDevice = m_vulkanDevice, allocation = bufferSliceAllocation]() mutable {
            vulkanDevice->GetPermanentBufferAllocator()->FreeBuffer(allocation);
        })));

    bufferSliceAllocation.Invalidate();
}

VulkanRHLBufferUpdateStrategy::VulkanRHLBufferUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo &createInfo,
                                                             bool requiresPermanentAllocation, vk::BufferUsageFlags requiredUsageFlags)
: m_vulkanDevice(createInfo.m_vulkanDevice), m_bufferUsage(createInfo.m_bufferUsage),
m_bufferMemoryProperties(createInfo.m_bufferMemoryProperties), m_requiresPermanentAllocation(requiresPermanentAllocation),
m_nativeBufferUsageFlags(requiredUsageFlags | Vulkan::RHLBufferUsageToVulkan(createInfo.m_bufferUsage)) { }

VulkanBufferSliceAllocation VulkanRHLBufferUpdateStrategy::AllocateBufferSlice(vk::DeviceSize bufferSize) const {
    if (m_requiresPermanentAllocation)
        return m_vulkanDevice->GetPermanentBufferAllocator()->AllocateBuffer(bufferSize, m_bufferMemoryProperties, m_nativeBufferUsageFlags);

    return m_vulkanDevice->GetTemporaryBufferAllocator()->AllocateBuffer(bufferSize, m_nativeBufferUsageFlags);
}

VulkanRHLBufferStagedUpdateStrategy::VulkanRHLBufferStagedUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo &createInfo)
: VulkanRHLBufferUpdateStrategy(createInfo, true, vk::BufferUsageFlagBits::eTransferDst) { }

void* VulkanRHLBufferStagedUpdateStrategy::BeginWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) {
    assert(!m_pendingWrite.IsValid());

    if (!updateContext.m_bufferAllocation->IsValid()) {
        *updateContext.m_bufferAllocation = AllocateBufferSlice(updateContext.m_bufferSize);
        if (!updateContext.m_bufferAllocation->IsValid())
            return nullptr;
    }

    VulkanStagingBufferAllocation stagingBufferAllocation = m_vulkanDevice->GetStagingBufferAllocator()->AllocateBuffer(writeInfo.m_writeSize);
    if (!stagingBufferAllocation.IsValid())
        return nullptr;

    m_pendingWrite = VulkanRHLBufferPendingWrite(stagingBufferAllocation);
    return stagingBufferAllocation.m_stagingBuffer->GetDataWriteDest();
}

void VulkanRHLBufferStagedUpdateStrategy::EndWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) {
    assert(m_pendingWrite.IsValid());

    VulkanStagingBufferAllocation stagingBufferAllocation = m_pendingWrite.m_stagingBufferAllocation;
    VulkanBufferSlice stagingBufferSlice({stagingBufferAllocation.m_stagingBuffer,
        {writeInfo.m_writeSize,0,0}});
    VulkanBufferSlice activeAllocationSubSlice({updateContext.m_bufferAllocation->m_bufferSlice.GetBuffer(),
        {writeInfo.m_writeSize, updateContext.m_bufferAllocation->m_bufferSlice.GetOffset() + writeInfo.m_writeOffset,
            updateContext.m_bufferAllocation->m_bufferSlice.GetAlignmentOffset()}});
    updateContext.m_workContext->GetCommandBuffer()->CopyBuffer(stagingBufferSlice, activeAllocationSubSlice);
    VulkanPipelineBarrier pipelineBarrier{};
    pipelineBarrier.TransitionBuffer(updateContext.m_bufferAllocation->m_bufferSlice.GetBuffer(),
        {vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite},
        m_bufferUsage,
        updateContext.m_bufferAllocation->m_bufferSlice.GetOffset(), updateContext.m_bufferAllocation->m_bufferSlice.GetSize());
    updateContext.m_workContext->GetCommandBuffer()->ExecutePipelineBarrier(std::move(pipelineBarrier));
    updateContext.m_workContext->AddSyncEvent(
        VulkanWorkSyncEvent(StaticDelegate<>([vulkanDevice = m_vulkanDevice, stagingBufferAllocation]() mutable {
            vulkanDevice->GetStagingBufferAllocator()->FreeBuffer(stagingBufferAllocation);
    })));

    m_pendingWrite.Invalidate();
}

VulkanRHLBufferBumpUpdateStrategy::VulkanRHLBufferBumpUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo &createInfo)
: VulkanRHLBufferUpdateStrategy(createInfo, false, {}) {
}

void* VulkanRHLBufferBumpUpdateStrategy::BeginWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) {
    *updateContext.m_bufferAllocation = AllocateBufferSlice(updateContext.m_bufferSize);
    if (!updateContext.m_bufferAllocation->IsValid())
        return nullptr;

    return static_cast<char*>(updateContext.m_bufferAllocation->m_bufferSlice.GetSliceWriteDest()) + writeInfo.m_writeOffset;
}

void VulkanRHLBufferBumpUpdateStrategy::EndWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) { }

VulkanRHLBufferRenameUpdateStrategy::VulkanRHLBufferRenameUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo &createInfo)
: VulkanRHLBufferUpdateStrategy(createInfo, true, {}) { }

void* VulkanRHLBufferRenameUpdateStrategy::BeginWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) {
    ClearMemory(*updateContext.m_bufferAllocation);
    *updateContext.m_bufferAllocation = AllocateBufferSlice(updateContext.m_bufferSize);

    if (!updateContext.m_bufferAllocation->IsValid())
        return nullptr;

    return static_cast<char*>(updateContext.m_bufferAllocation->m_bufferSlice.GetSliceWriteDest()) + writeInfo.m_writeOffset;
}

void VulkanRHLBufferRenameUpdateStrategy::EndWrite(const VulkanRHLBufferUpdateContext &updateContext, const VulkanRHLBufferWriteInfo &writeInfo) {}
