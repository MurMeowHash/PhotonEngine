#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "VulkanPipelineLayout.h"
#include "Shaders/VulkanShaderPipeline.h"

class VulkanPipeline {
public:
    virtual ~VulkanPipeline() = default;
    [[nodiscard]] vk::Pipeline GetHandle() const;
    [[nodiscard]] VulkanPipelineLayout* GetPipelineLayout() const;
protected:
    vk::raii::Pipeline m_handle = nullptr;
    VulkanPipelineLayout* m_pipelineLayout = nullptr;
};
