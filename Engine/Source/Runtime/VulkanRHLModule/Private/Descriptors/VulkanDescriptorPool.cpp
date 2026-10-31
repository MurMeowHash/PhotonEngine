#include "../../Public/Descriptors/VulkanDescriptorPool.h"
#include "Device/VulkanDevice.h"

VulkanDescriptorPool* VulkanDescriptorPool::Create(const VulkanDescriptorPoolCreateInfo &createInfo,
                                                   InOutCreateParams<Photon::Result> *inOutCreateParams) {
    vk::DescriptorPoolCreateInfo vulkanCreateInfo{};
    if (!createInfo.m_useBump)
        vulkanCreateInfo.flags |= vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;

    vulkanCreateInfo.poolSizeCount = createInfo.m_descriptorPoolSizes.size();
    vulkanCreateInfo.pPoolSizes = createInfo.m_descriptorPoolSizes.data();
    vulkanCreateInfo.maxSets = createInfo.m_maxSize;

    vk::ResultValue<vk::raii::DescriptorPool> descriptorPoolWrapper = createInfo.m_vulkanDevice->GetHandle().createDescriptorPool(vulkanCreateInfo);
    if (descriptorPoolWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanDescriptorPool* instance = Photon::AllocateObject<VulkanDescriptorPool>(inOutCreateParams);
    instance->m_handle = std::move(descriptorPoolWrapper.value);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::DescriptorPool VulkanDescriptorPool::GetHandle() const {
    return m_handle;
}
