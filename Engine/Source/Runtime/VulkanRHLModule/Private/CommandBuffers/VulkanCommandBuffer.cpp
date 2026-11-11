#include "../../Public/CommandBuffers/VulkanCommandBuffer.h"
#include "Device/VulkanDevice.h"
#include "Resources/VulkanRHLResource.h"

VulkanCommandBuffer * VulkanCommandBuffer::Create(const VulkanCommandBufferCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    vk::CommandBufferAllocateInfo allocateInfo{};
    allocateInfo.level = Photon::Vulkan::DeriveLevelFromType(createInfo.m_commandBufferType);
    allocateInfo.commandBufferCount = 1;
    allocateInfo.commandPool = createInfo.m_commandPool;
    vk::ResultValue<std::vector<vk::raii::CommandBuffer>> commandBufferAllocateRes =
        createInfo.m_vulkanDevice->GetHandle().allocateCommandBuffers(allocateInfo);

    if (commandBufferAllocateRes.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanCommandBuffer* instance = Photon::AllocateObject<VulkanCommandBuffer>(inOutCreateParams);
    instance->m_handle = std::move(commandBufferAllocateRes.value.front());
    instance->m_commandBufferType = createInfo.m_commandBufferType;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

VulkanCommandBuffer* VulkanCommandBuffer::Create(const VulkanCommandBufferExistingCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanCommandBuffer* instance = Photon::AllocateObject<VulkanCommandBuffer>(inOutCreateParams);
    instance->m_handle = std::move(createInfo.m_commandBuffer);
    instance->m_commandBufferType = createInfo.m_commandBufferType;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

VulkanCommandBufferType VulkanCommandBuffer::GetCommandBufferType() const {
    return m_commandBufferType;
}

vk::CommandBuffer VulkanCommandBuffer::GetHandle() const {
    return *m_handle;
}

Photon::Result VulkanCommandBuffer::Begin() const {
    vk::CommandBufferBeginInfo beginInfo{};
    vk::Result beginResult = m_handle.begin(beginInfo);
    return beginResult == vk::Result::eSuccess ? Photon::Result::Success : Photon::Result::UnknownFailure;
}

Photon::Result VulkanCommandBuffer::End() const {
    vk::Result endResult = m_handle.end();
    return endResult == vk::Result::eSuccess ? Photon::Result::Success : Photon::Result::UnknownFailure;
}

void VulkanCommandBuffer::Reset() {
    vk::Result resetResult = m_handle.reset();
    if (resetResult == vk::Result::eSuccess)
        m_onReset.Invoke();
}

void VulkanCommandBuffer::ExecutePipelineBarrier(VulkanPipelineBarrier&& pipelineBarrier) const {
    VulkanTransitionInfo transitionInfo = pipelineBarrier.PackTransitionInfo();

    if (transitionInfo.m_bufferMemoryBarriers.empty() && transitionInfo.m_imageMemoryBarriers.empty())
        return;

    vk::DependencyInfo dependencyInfo{};
    dependencyInfo.bufferMemoryBarrierCount = transitionInfo.m_bufferMemoryBarriers.size();
    dependencyInfo.pBufferMemoryBarriers = transitionInfo.m_bufferMemoryBarriers.data();
    dependencyInfo.imageMemoryBarrierCount = transitionInfo.m_imageMemoryBarriers.size();
    dependencyInfo.pImageMemoryBarriers = transitionInfo.m_imageMemoryBarriers.data();
    m_handle.pipelineBarrier2(dependencyInfo);
}

void VulkanCommandBuffer::CopyBuffer(const VulkanBufferSlice& srcBuffer, const VulkanBufferSlice& dstBuffer) const {
    m_handle.copyBuffer(srcBuffer.GetBuffer()->GetHandle(), dstBuffer.GetBuffer()->GetHandle(),
        {vk::BufferCopy(srcBuffer.GetOffset(), dstBuffer.GetOffset(), srcBuffer.GetSize())});
}