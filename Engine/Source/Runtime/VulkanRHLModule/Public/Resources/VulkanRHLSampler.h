#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanRHLResourceDefinitions.h"
#include "Pooling/CacheProvider.h"
#include "VulkanRHLResource.h"

namespace Vulkan {
    [[nodiscard]] inline vk::Filter TranslateRHLSampleFilter(VulkanRHLSampleFilter rhlFilter) {
        switch (rhlFilter) {
            case VulkanRHLSampleFilter::Point:
                return vk::Filter::eNearest;
            case VulkanRHLSampleFilter::Bilinear:
            case VulkanRHLSampleFilter::Trilinear:
                return vk::Filter::eLinear;
            default:
                throw std::runtime_error("");
        }
    }

    [[nodiscard]] inline vk::SamplerMipmapMode TranslateRHLSampleFilterToMipMode(VulkanRHLSampleFilter rhlFilter) {
        switch (rhlFilter) {
            case VulkanRHLSampleFilter::Point:
                return vk::SamplerMipmapMode::eNearest;
            case VulkanRHLSampleFilter::Bilinear:
                return vk::SamplerMipmapMode::eNearest;
            case VulkanRHLSampleFilter::Trilinear:
                return vk::SamplerMipmapMode::eLinear;
            default:
                throw std::runtime_error("");
        }
    }

    [[nodiscard]] inline vk::SamplerAddressMode TranslateRHLAddressMode(VulkanRHLSampleAddressMode rhlAddressMode) {
        switch (rhlAddressMode) {
            case VulkanRHLSampleAddressMode::Repeat:
                return vk::SamplerAddressMode::eRepeat;
            case VulkanRHLSampleAddressMode::ClampToEdge:
                return vk::SamplerAddressMode::eClampToEdge;
            default:
                throw std::runtime_error("");
        }
    }
}

class VulkanDevice;
class VulkanRHLSampler;

class VulkanRHLSamplerDescriptor : public CacheDescriptorImmutable {
public:
    VulkanRHLSamplerDescriptor(
        VulkanRHLSampleFilter filter,
        VulkanRHLSampleAddressMode addressModeU,
        VulkanRHLSampleAddressMode addressModeV,
        VulkanRHLSampleAddressMode addressModeW
        )
    : m_filter(filter),
    m_addressModeU(addressModeU),
    m_addressModeV(addressModeV),
    m_addressModeW(addressModeW) { }

    bool operator==(const VulkanRHLSamplerDescriptor&) const = default;
protected:
    void GenerateIdentifier(CacheHasher& hasher) const override;
private:
    VulkanRHLSampleFilter m_filter;
    VulkanRHLSampleAddressMode m_addressModeU;
    VulkanRHLSampleAddressMode m_addressModeV;
    VulkanRHLSampleAddressMode m_addressModeW;

    friend class VulkanRHLSampler;
};

struct VulkanRHLSamplerCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanRHLSamplerDescriptor* m_desc;
};

class VulkanRHLSampler : public VulkanRHLResource {
public:
    static VulkanRHLSampler* Create(const VulkanRHLSamplerCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] vk::Sampler GetHandle() const;
private:
    vk::raii::Sampler m_handle = nullptr;
};

struct VulkanRHLSamplerCacheCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanRHLSamplerCache : public CacheProvider<VulkanRHLSampler, VulkanRHLSamplerDescriptor> {
protected:
    VulkanRHLSampler* CreateCached(const VulkanRHLSamplerDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;
public:
    static VulkanRHLSamplerCache* Create(const VulkanRHLSamplerCacheCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
private:
    VulkanDevice* m_vulkanDevice = nullptr;
};
