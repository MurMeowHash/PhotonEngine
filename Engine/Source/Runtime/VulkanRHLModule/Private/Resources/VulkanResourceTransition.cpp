#include "../Public/Resources/VulkanResourceTransition.h"
#include "Device/VulkanDevice.h"
#include "Resources/VulkanRHLTexture.h"
#include "Synchronization/VulkanBinarySemaphore.h"
#include "Resources/VulkanResourceUtils.h"

VulkanRHLResourceTransitionRequestBatch::VulkanRHLResourceTransitionRequestBatch(VulkanRHLPipeline srcPipeline, VulkanRHLPipeline destPipeline)
: m_srcPipeline(srcPipeline), m_destPipeline(destPipeline) { }

void VulkanRHLResourceTransitionRequestBatch::AddTextureTransitionRequest(VulkanRHLTextureTransitionRequest &&textureRequest) {
    m_textureTransitionRequests.emplace_back(textureRequest);
}

const std::vector<VulkanRHLTextureTransitionRequest> & VulkanRHLResourceTransitionRequestBatch::GetTextureTransitionRequests() const {
    return m_textureTransitionRequests;
}

VulkanRHLPipeline VulkanRHLResourceTransitionRequestBatch::GetSrcPipeline() const {
    return m_srcPipeline;
}

VulkanRHLPipeline VulkanRHLResourceTransitionRequestBatch::GetDestPipeline() const {
    return m_destPipeline;
}

VulkanRHLPendingTransition::VulkanRHLPendingTransition(VulkanDevice *vulkanDevice, VulkanRHLPipeline srcPipeline, VulkanRHLPipeline destPipeline)
: m_vulkanDevice(vulkanDevice), m_srcPipeline(srcPipeline), m_destPipeline(destPipeline) {
    m_srcVulkanQueue = GetVulkanQueueByRHLPipeline(srcPipeline);
    m_destVulkanQueue = GetVulkanQueueByRHLPipeline(destPipeline);
    if (IsCrossPipeline()) {
        m_vulkanDevice->TryAllocateSemaphore(m_transitionSemaphore);
    }
}

void VulkanRHLPendingTransition::CreateTexturePendingTransition(const VulkanRHLTextureTransitionRequest &textureRequest) {
    VulkanImagePendingTransition pendingTransition{};
    pendingTransition.m_rhlTexture = textureRequest.m_rhlTexture;
    pendingTransition.m_srcScope = CreateResourceTransitionScope(textureRequest.m_rhlTexture, textureRequest.m_srcUsage, true);
    pendingTransition.m_dstScope = CreateResourceTransitionScope(textureRequest.m_rhlTexture, textureRequest.m_dstUsage, false);
    m_imagePendingTransitions.emplace_back(pendingTransition);
}

const std::vector<VulkanImagePendingTransition> & VulkanRHLPendingTransition::GetImagePendingTransitions() const {
    return m_imagePendingTransitions;
}

VulkanRHLPipeline VulkanRHLPendingTransition::GetSrcPipeline() const {
    return m_srcPipeline;
}

VulkanRHLPipeline VulkanRHLPendingTransition::GetDestPipeline() const {
    return m_destPipeline;
}

uint32_t VulkanRHLPendingTransition::GetSrcQueueFamily() const {
    return m_srcVulkanQueue == nullptr ? vk::QueueFamilyIgnored : m_srcVulkanQueue->GetQueueFamilyIndex();
}

uint32_t VulkanRHLPendingTransition::GetDestQueueFamily() const {
    return m_destVulkanQueue == nullptr ? vk::QueueFamilyIgnored : m_destVulkanQueue->GetQueueFamilyIndex();
}

bool VulkanRHLPendingTransition::IsCrossPipeline() const {
    return m_srcPipeline != m_destPipeline;
}

std::shared_ptr<VulkanBinarySemaphore> VulkanRHLPendingTransition::GetTransitionSemaphore() const {
    return m_transitionSemaphore;
}

VulkanResourceTransitionScope VulkanRHLPendingTransition::CreateResourceTransitionScope(VulkanRHLViewableResource* rhlViewableResource,
    VulkanRHLPipelineUsage usage, bool isSrcScope) {
    if (isSrcScope && usage == VulkanRHLPipelineUsage::AutoUniform)
        usage = rhlViewableResource->GetUniformPipelineUsage();

    VulkanResourceTransitionScope transitionScope{};
    transitionScope.m_vulkanScope = Vulkan::TranslatePipelineUsageToTransitionScope(usage, isSrcScope);
    transitionScope.m_pipelineUsage = usage;
    return transitionScope;
}

VulkanQueue* VulkanRHLPendingTransition::GetVulkanQueueByRHLPipeline(VulkanRHLPipeline pipeline) const {
    VulkanQueue* queue;
    bool acquiredQueue = m_vulkanDevice->TryGetQueue(pipeline, queue);
    return acquiredQueue ? queue : nullptr;
}
