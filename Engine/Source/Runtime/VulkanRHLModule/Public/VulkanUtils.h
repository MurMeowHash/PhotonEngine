#pragma once

#include <vulkan/vulkan.hpp>
#include <functional>
#include "CoreUtils.h"
#include "CoreGlobals.h"
#include "VulkanGlobals.h"
#include "Resources/VulkanRHLResourceDefinitions.h"
#include "VulkanDefinitions.h"
#include "Shaders/VulkanShaderDefinitions.h"
#include <glm/glm.hpp>

namespace Photon::Vulkan {
    template<typename TBitType>
    struct FlagsHasher {
        size_t operator()(vk::Flags<TBitType> flags) const noexcept {
            using TMask = typename vk::Flags<TBitType>::MaskType;
            return std::hash<TMask>{}(static_cast<TMask>(flags));
        }
    };

    inline uint32_t EngineToVulkanVersion(Core::Version version) {
        return VK_MAKE_VERSION(version.m_major, version.m_minor, version.m_patch);
    }

    inline uint32_t EngineToVulkanApiVersion(Core::VulkanApiVersion apiVersion) {
        return VK_MAKE_API_VERSION(apiVersion.m_versionVariant, apiVersion.m_versionMajor,
            apiVersion.m_versionMinor, apiVersion.m_versionPatch);
    }

    inline vk::ShaderStageFlagBits RHLToVulkanShaderStage(VulkanRHLShaderStage rhlShaderStage) {
        switch (rhlShaderStage) {
            case VulkanRHLShaderStage::Vertex:
                return vk::ShaderStageFlagBits::eVertex;
            case VulkanRHLShaderStage::Fragment:
                return vk::ShaderStageFlagBits::eFragment;
            default:
                throw std::runtime_error("");
        }
    }

    inline vk::PrimitiveTopology RHLPrimitiveToVulkanTopology(RHLPrimitiveType primitiveType) {
        switch (primitiveType) {
            case RHLPrimitiveType::Triangle:
                return vk::PrimitiveTopology::eTriangleList;
            default:
                throw std::runtime_error("");
        }
    }

    inline vk::BufferUsageFlags RHLBufferUsageToVulkan(VulkanRHLBufferUsage bufferUsage) {
        vk::BufferUsageFlags bufferUsageFlags{};

        if (IS_FLAG_SET(VulkanRHLBufferUsage::VertexBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eVertexBuffer;

        if (IS_FLAG_SET(VulkanRHLBufferUsage::IndexBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eIndexBuffer;

        if (IS_FLAG_SET(VulkanRHLBufferUsage::UniformBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eUniformBuffer;

        return bufferUsageFlags;
    }

    inline vk::IndexType GetIndexType(uint32_t elementSize) {
        if (elementSize == 1)
            return vk::IndexType::eUint8;

        if (elementSize == 2)
            return vk::IndexType::eUint16;

        return vk::IndexType::eUint32;
    }

    inline vk::DeviceSize GetBufferAlignment(vk::BufferUsageFlags bufferUsage, const vk::PhysicalDeviceLimits& deviceLimits) {
        constexpr vk::DeviceSize defaultAlignment = 16;

        vk::DeviceSize bufferAlignment = defaultAlignment;
        if ((bufferUsage | vk::BufferUsageFlagBits::eUniformBuffer) == vk::BufferUsageFlagBits::eUniformBuffer)
            bufferAlignment = deviceLimits.minUniformBufferOffsetAlignment;

        return bufferAlignment;
    }
}

namespace VulkanRHL {
    [[nodiscard]] inline bool IsFormatCompatibleWithShader(VulkanRHLFormat format, VulkanRHLShaderFormat shaderFormat) {
        return g_rhlStaticFormatInfo[format].m_channelsCount >= g_rhlStaticShaderFormatInfo[shaderFormat].m_channelsCount
            && g_rhlStaticFormatInfo[format].m_channelsType == g_rhlStaticShaderFormatInfo[shaderFormat].m_channelsType;
    }

    [[nodiscard]] inline uint32_t GetMipDimensionSize(uint32_t originalDimSize, uint32_t mip) {
        return std::max(1u, originalDimSize >> mip);
    }

    [[nodiscard]] inline uint64_t CalcTextureMipSize(const glm::u32vec3& textureExtent, uint32_t mip, const VulkanRHLFormatInfo& formatInfo) {
        const uint64_t mipWidth = GetMipDimensionSize(textureExtent.x, mip);
        const uint64_t mipHeight = GetMipDimensionSize(textureExtent.y, mip);
        const uint64_t mipDepth = GetMipDimensionSize(textureExtent.z, mip);

        return mipWidth * mipHeight * mipDepth * formatInfo.m_blockSize;
    }
}

namespace Vulkan {
    [[nodiscard]] inline VulkanResourceTilingType DeduceImageTilingFromRHLUsage(VulkanRHLTextureUsage usage) {
        return VulkanResourceTilingType::Optimal; // TODO: If I ever want a readback specify linear from usage
    }

    [[nodiscard]] inline vk::ImageType RHLImageTypeToVulkan(VulkanRHLTextureType textureType) {
        switch (textureType) {
            case VulkanRHLTextureType::T_2D:
            case VulkanRHLTextureType::T_Cube:
                return vk::ImageType::e2D;
            default:
                throw std::runtime_error("");
        }
    }

    [[nodiscard]] inline vk::ImageUsageFlags RHLImageUsageToVulkan(VulkanRHLTextureUsage usage) {
        vk::ImageUsageFlags vulkanImageUsage{};

        if (IS_FLAG_SET(usage, VulkanRHLTextureUsage::RenderTarget))
            vulkanImageUsage |= vk::ImageUsageFlagBits::eColorAttachment;

        if (IS_FLAG_SET(usage, VulkanRHLTextureUsage::DepthStencilTarget))
            vulkanImageUsage |= vk::ImageUsageFlagBits::eDepthStencilAttachment;

        if (IS_FLAG_SET(usage, VulkanRHLTextureUsage::Sampled))
            vulkanImageUsage |= vk::ImageUsageFlagBits::eSampled;

        return vulkanImageUsage;
    }

    [[nodiscard]] inline vk::ImageAspectFlags GetFullAspectFlagsFromFormat(vk::Format format) {
        switch (format){
            case vk::Format::eD16UnormS8Uint:
            case vk::Format::eD24UnormS8Uint:
            case vk::Format::eD32SfloatS8Uint:
                return vk::ImageAspectFlagBits::eDepth |
                       vk::ImageAspectFlagBits::eStencil;

            case vk::Format::eD16Unorm:
            case vk::Format::eX8D24UnormPack32:
            case vk::Format::eD32Sfloat:
                return vk::ImageAspectFlagBits::eDepth;

            case vk::Format::eS8Uint:
                return vk::ImageAspectFlagBits::eStencil;

            default:
                return vk::ImageAspectFlagBits::eColor;
        }
    }

    [[nodiscard]] inline vk::Extent3D ToVulkanExtent(const glm::u32vec3& extent) {
        return vk::Extent3D(extent.x, extent.y, extent.z);
    }

    [[nodiscard]] inline bool IsDescriptorBuffer(vk::DescriptorType descriptorType) {
        return descriptorType == vk::DescriptorType::eUniformBuffer;
    }

    [[nodiscard]] inline bool IsDescriptorImage(vk::DescriptorType descriptorType) {
        return descriptorType == vk::DescriptorType::eSampledImage
            || descriptorType == vk::DescriptorType::eSampler;
    }
}