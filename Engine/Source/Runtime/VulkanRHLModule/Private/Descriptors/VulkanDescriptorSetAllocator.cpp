#include "../Public/Descriptors/VulkanDescriptorSetAllocator.h"

#include <ranges>

#include "Descriptors/VulkanDescriptorSet.h"
#include "Configurations/VulkanResourceConfiguration.h"

VulkanTemporaryDescriptorSetAllocator* VulkanTemporaryDescriptorSetAllocator::Create(
    const VulkanTemporaryDescriptorSetAllocatorCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanTemporaryDescriptorSetAllocator* instance = Photon::AllocateObject<VulkanTemporaryDescriptorSetAllocator>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

VulkanDescriptorSetAllocation VulkanTemporaryDescriptorSetAllocator::AllocateDescriptorSets(const VulkanDescriptorSetAllocationRequest &request) {
    const VulkanDescriptorBindingTypesHandle& descriptorTypesHandle = request.m_descriptorSetLayout->GetBindingTypesHandle();
    auto descriptorPoolIterator = m_descriptorPools.find(descriptorTypesHandle);
    if (descriptorPoolIterator == m_descriptorPools.end()) {
        VulkanDescriptorPoolAllocatorCreateInfo allocatorCreateInfo{};
        allocatorCreateInfo.m_vulkanDevice = m_vulkanDevice;
        allocatorCreateInfo.m_typesHandle = &descriptorTypesHandle;
        allocatorCreateInfo.m_maxSize = Photon::Vulkan::DescriptorPoolAllocationConfiguration::g_maxTemporaryDescriptorPoolSize;
        auto emplaceIterator = m_descriptorPools.emplace(descriptorTypesHandle, VulkanDescriptorPoolAllocator({allocatorCreateInfo}));
        descriptorPoolIterator = emplaceIterator.first;
    }

    return descriptorPoolIterator->second.Allocate(request);
}

void VulkanTemporaryDescriptorSetAllocator::Invalidate() {
    for (VulkanDescriptorPoolAllocator& descriptorPool : m_descriptorPools | std::views::values)
        descriptorPool.Invalidate();
}

VulkanTemporaryDescriptorSetAllocatorPool::VulkanTemporaryDescriptorSetAllocatorPool()
: BulkPool(PoolLimits::Unlimited()) { }

void VulkanTemporaryDescriptorSetAllocatorPool::ResetObject(VulkanTemporaryDescriptorSetAllocator *object) {
    object->Invalidate();
}

VulkanTemporaryDescriptorSetAllocator* VulkanTemporaryDescriptorSetAllocatorPool::CreateObject(
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanTemporaryDescriptorSetAllocatorCreateInfo createInfo{m_vulkanDevice};
    return VulkanTemporaryDescriptorSetAllocator::Create(createInfo, inOutCreateParams);
}

VulkanTemporaryDescriptorSetAllocatorPool* VulkanTemporaryDescriptorSetAllocatorPool::Create(
    const VulkanTemporaryDescriptorSetAllocatorPoolCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanTemporaryDescriptorSetAllocatorPool* instance = Photon::AllocateObject<VulkanTemporaryDescriptorSetAllocatorPool>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}
