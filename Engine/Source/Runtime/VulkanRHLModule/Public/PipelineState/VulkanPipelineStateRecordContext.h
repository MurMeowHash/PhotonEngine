#pragma once

#include <vulkan/vulkan.hpp>

class VulkanCommandBuffer;
class VulkanDevice;
class VulkanRHLCommandWorkContext;

struct VulkanPipelineStateRecordContext {
    VulkanDevice* m_vulkanDevice;
    VulkanRHLCommandWorkContext* m_workContext;
    vk::PipelineBindPoint m_pipelineBindPoint;
};