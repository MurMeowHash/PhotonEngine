#pragma once

#include <vulkan/vulkan.hpp>
#include <memory>
#include "VulkanDefinitions.h"
#include "VulkanRHLResourceDefinitions.h"

class VulkanRHLViewableResource;
class VulkanRHLTexture;
class VulkanDevice;
class VulkanQueue;
class VulkanBinarySemaphore;

struct VulkanRHLTextureTransitionRequest {
    VulkanRHLTexture* m_rhlTexture;
    VulkanRHLPipelineUsage m_srcUsage;
    VulkanRHLPipelineUsage m_dstUsage;
};

class VulkanRHLResourceTransitionRequestBatch {
public:
    VulkanRHLResourceTransitionRequestBatch(VulkanRHLPipeline srcPipeline, VulkanRHLPipeline destPipeline);

    void AddTextureTransitionRequest(VulkanRHLTextureTransitionRequest&& textureRequest);
    [[nodiscard]] const std::vector<VulkanRHLTextureTransitionRequest>& GetTextureTransitionRequests() const;
    [[nodiscard]] VulkanRHLPipeline GetSrcPipeline() const;
    [[nodiscard]] VulkanRHLPipeline GetDestPipeline() const;
private:
    std::vector<VulkanRHLTextureTransitionRequest> m_textureTransitionRequests;
    VulkanRHLPipeline m_srcPipeline{};
    VulkanRHLPipeline m_destPipeline{};
};

struct VulkanResourceTransitionScope {
    VulkanTransitionTranslateData m_vulkanScope;
    VulkanRHLPipelineUsage m_pipelineUsage;
};

struct VulkanImagePendingTransition {
    VulkanRHLTexture* m_rhlTexture;
    VulkanResourceTransitionScope m_srcScope;
    VulkanResourceTransitionScope m_dstScope;
};

class VulkanRHLPendingTransition {
public:
    VulkanRHLPendingTransition(VulkanDevice* vulkanDevice, VulkanRHLPipeline srcPipeline, VulkanRHLPipeline destPipeline);
    void CreateTexturePendingTransition(const VulkanRHLTextureTransitionRequest& textureRequest);
    [[nodiscard]] const std::vector<VulkanImagePendingTransition>& GetImagePendingTransitions() const;
    [[nodiscard]] VulkanRHLPipeline GetSrcPipeline() const;
    [[nodiscard]] VulkanRHLPipeline GetDestPipeline() const;
    [[nodiscard]] uint32_t GetSrcQueueFamily() const;
    [[nodiscard]] uint32_t GetDestQueueFamily() const;
    [[nodiscard]] bool IsCrossPipeline() const;
    [[nodiscard]] std::shared_ptr<VulkanBinarySemaphore> GetTransitionSemaphore() const;
private:
    VulkanDevice* m_vulkanDevice;

    std::vector<VulkanImagePendingTransition> m_imagePendingTransitions;
    VulkanRHLPipeline m_srcPipeline{};
    VulkanRHLPipeline m_destPipeline{};
    VulkanQueue* m_srcVulkanQueue = nullptr;
    VulkanQueue* m_destVulkanQueue = nullptr;
    std::shared_ptr<VulkanBinarySemaphore> m_transitionSemaphore = nullptr;

    [[nodiscard]] static VulkanResourceTransitionScope CreateResourceTransitionScope(VulkanRHLViewableResource* rhlViewableResource,
        VulkanRHLPipelineUsage usage, bool isSrcScope);

    [[nodiscard]] VulkanQueue* GetVulkanQueueByRHLPipeline(VulkanRHLPipeline pipeline) const;
};