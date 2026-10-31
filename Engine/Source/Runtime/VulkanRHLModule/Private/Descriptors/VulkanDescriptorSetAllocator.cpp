#include "../Public/Descriptors/VulkanDescriptorSetAllocator.h"

VulkanDescriptorSetAllocator* VulkanDescriptorSetAllocator::Create(const VulkanDescriptorSetAllocatorCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanDescriptorSetAllocator* instance = Photon::AllocateObject<VulkanDescriptorSetAllocator>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void VulkanDescriptorSetAllocator::AllocateDescriptorSet(const VulkanDescriptorBindingTypesHandle &typesHandle) {

}