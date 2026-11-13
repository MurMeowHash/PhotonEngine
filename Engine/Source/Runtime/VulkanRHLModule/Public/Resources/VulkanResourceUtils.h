#pragma once

#include <vulkan/vulkan.hpp>
#include "VulkanDefinitions.h"
#include "VulkanRHLResourceDefinitions.h"
#include <stdexcept>

namespace Vulkan {
    [[nodiscard]] inline VulkanTransitionTranslateData TranslatePipelineUsageToTransitionScope(VulkanRHLPipelineUsage usage, bool isSrcScope) {
        VulkanTransitionTranslateData transitionScope{};

        switch (usage) {
            case VulkanRHLPipelineUsage::DontCare:
                transitionScope.m_pipelineStage = vk::PipelineStageFlagBits2::eAllCommands;
                transitionScope.m_access = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
                transitionScope.m_imageLayout = vk::ImageLayout::eUndefined;
                break;
            case VulkanRHLPipelineUsage::None:
            case VulkanRHLPipelineUsage::AutoUniform:
                transitionScope.m_pipelineStage = vk::PipelineStageFlagBits2::eNone;
                transitionScope.m_access = vk::AccessFlagBits2::eNone;
                transitionScope.m_imageLayout = vk::ImageLayout::eUndefined;
                break;
            case VulkanRHLPipelineUsage::RenderTarget:
                transitionScope.m_pipelineStage = vk::PipelineStageFlagBits2::eColorAttachmentOutput;
                transitionScope.m_access = vk::AccessFlagBits2::eColorAttachmentWrite;
                transitionScope.m_imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
                break;
            case VulkanRHLPipelineUsage::Present:
                transitionScope.m_pipelineStage = isSrcScope ? vk::PipelineStageFlagBits2::eColorAttachmentOutput : vk::PipelineStageFlagBits2::eNone;
                transitionScope.m_access = vk::AccessFlagBits2::eNone;
                transitionScope.m_imageLayout = vk::ImageLayout::ePresentSrcKHR;
                break;
            case VulkanRHLPipelineUsage::DepthTarget:
                transitionScope.m_pipelineStage = vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests;
                transitionScope.m_access = vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
                transitionScope.m_imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
                break;
            case VulkanRHLPipelineUsage::GFXShaderRead:
                transitionScope.m_pipelineStage = vk::PipelineStageFlagBits2::eVertexShader | vk::PipelineStageFlagBits2::eFragmentShader;
                transitionScope.m_access = vk::AccessFlagBits2::eShaderSampledRead;
                transitionScope.m_imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                break;
            default:
                throw std::runtime_error("");
        }

        return transitionScope;
    }

    [[nodiscard]] inline VulkanTransitionTranslateData DeduceTransitionDataFromLayout(vk::ImageLayout layout) {
        VulkanTransitionTranslateData transitionData{};
        transitionData.m_imageLayout = layout;

        switch (layout) {
            case vk::ImageLayout::eTransferDstOptimal:
                transitionData.m_pipelineStage = vk::PipelineStageFlagBits2::eTransfer;
                transitionData.m_access = vk::AccessFlagBits2::eTransferWrite;
                break;
            case vk::ImageLayout::eUndefined:
                transitionData.m_pipelineStage = vk::PipelineStageFlagBits2::eNone;
                transitionData.m_access = vk::AccessFlagBits2::eNone;
                break;
            default:
                throw std::runtime_error("");
        }

        return transitionData;
    }

    [[nodiscard]] inline bool IsUsageValidForTextureOperations(VulkanRHLPipelineUsage usage) {
        return usage != VulkanRHLPipelineUsage::None
        && usage != VulkanRHLPipelineUsage::DontCare
        && usage != VulkanRHLPipelineUsage::AutoUniform;
    }

    [[nodiscard]] inline vk::ImageUsageFlags GetRequiredImageUsage() {
        return vk::ImageUsageFlagBits::eTransferDst;
    }

    [[nodiscard]] inline VulkanTransitionTranslateData DeduceTransitionDataFromBufferUsage(VulkanRHLBufferUsage bufferUsage) {
        VulkanTransitionTranslateData transitionData{};

        if (IS_FLAG_SET(bufferUsage, VulkanRHLBufferUsage::VertexBuffer)) {
            transitionData.m_pipelineStage |= vk::PipelineStageFlagBits2::eVertexAttributeInput;
            transitionData.m_access |= vk::AccessFlagBits2::eVertexAttributeRead;
        }

        if (IS_FLAG_SET(bufferUsage, VulkanRHLBufferUsage::IndexBuffer)) {
            transitionData.m_pipelineStage |= vk::PipelineStageFlagBits2::eIndexInput;
            transitionData.m_access |= vk::AccessFlagBits2::eIndexRead;
        }

        if (IS_FLAG_SET(bufferUsage, VulkanRHLBufferUsage::UniformBuffer)) {
            transitionData.m_pipelineStage |= vk::PipelineStageFlagBits2::eVertexShader | vk::PipelineStageFlagBits2::eFragmentShader;
            transitionData.m_access |= vk::AccessFlagBits2::eUniformRead;
        }

        return transitionData;
    }

    [[nodiscard]] inline vk::ImageLayout GetDefaultLayout(VulkanRHLTexture* rhlTexture, VulkanRHLPipelineUsage rhlUsage) {
        switch (rhlUsage) {
            case VulkanRHLPipelineUsage::GFXShaderRead:
                return vk::ImageLayout::eShaderReadOnlyOptimal;
            default:
                throw std::runtime_error("");
        }
    }
}