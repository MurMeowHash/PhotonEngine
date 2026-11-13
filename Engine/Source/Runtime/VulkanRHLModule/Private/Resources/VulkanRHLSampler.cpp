#include "../../Public/Resources/VulkanRHLSampler.h"
#include "Device/VulkanDevice.h"

void VulkanRHLSamplerDescriptor::GenerateIdentifier(CacheHasher& hasher) const {
    hasher.Combine(m_filter)
        .Combine(m_addressModeU)
        .Combine(m_addressModeV)
        .Combine(m_addressModeW);
}

VulkanRHLSampler* VulkanRHLSampler::Create(const VulkanRHLSamplerCreateInfo &createInfo,
                                           InOutCreateParams<Photon::Result> *inOutCreateParams) {
    vk::SamplerCreateInfo samplerCreateInfo{};
    samplerCreateInfo.magFilter = Vulkan::TranslateRHLSampleFilter(createInfo.m_desc->m_filter);
    samplerCreateInfo.minFilter = Vulkan::TranslateRHLSampleFilter(createInfo.m_desc->m_filter);
    samplerCreateInfo.mipmapMode = Vulkan::TranslateRHLSampleFilterToMipMode(createInfo.m_desc->m_filter);
    samplerCreateInfo.addressModeU = Vulkan::TranslateRHLAddressMode(createInfo.m_desc->m_addressModeU);
    samplerCreateInfo.addressModeV = Vulkan::TranslateRHLAddressMode(createInfo.m_desc->m_addressModeV);
    samplerCreateInfo.addressModeW = Vulkan::TranslateRHLAddressMode(createInfo.m_desc->m_addressModeW);

    vk::ResultValue<vk::raii::Sampler> samplerWrapper = createInfo.m_vulkanDevice->GetHandle().createSampler(samplerCreateInfo);
    if (samplerWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanRHLSampler* instance = Photon::AllocateObject<VulkanRHLSampler>(inOutCreateParams);
    instance->m_handle = std::move(samplerWrapper.value);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::Sampler VulkanRHLSampler::GetHandle() const {
    return m_handle;
}

VulkanRHLSampler* VulkanRHLSamplerCache::CreateCached(const VulkanRHLSamplerDescriptor &desc, void *allocatedMemory) {
    VulkanRHLSamplerCreateInfo createInfo{m_vulkanDevice, &desc};
    InOutCreateParams<Photon::Result> inOut{};
    inOut.m_preAllocatedMemory = allocatedMemory;
    return VulkanRHLSampler::Create(createInfo, &inOut);
}

VulkanRHLSamplerCache* VulkanRHLSamplerCache::Create(const VulkanRHLSamplerCacheCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLSamplerCache* instance = Photon::AllocateObject<VulkanRHLSamplerCache>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}
