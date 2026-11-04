#include "../../Public/Descriptors/VulkanDescriptorPool.h"
#include "Device/VulkanDevice.h"

bool VulkanDescriptorPool::TryAllocate(const VulkanDescriptorSetAllocationRequest &request,
    VulkanDescriptorSetAllocation &outAllocation) {
    vk::DescriptorSetLayout vulkanDescriptorSetLayout = request.m_descriptorSetLayout->GetHandle();
    vk::DescriptorSetAllocateInfo allocInfo{};
    allocInfo.pSetLayouts = &vulkanDescriptorSetLayout;
    allocInfo.descriptorSetCount = request.m_setsCount;
    allocInfo.descriptorPool = *m_handle;

    vk::ResultValue<std::vector<vk::DescriptorSet>> allocationWrapper =
        m_vulkanDevice->GetRawHandle().allocateDescriptorSets(allocInfo);

    if (allocationWrapper.result == vk::Result::eSuccess) {
        outAllocation.m_descriptorSets = std::move(allocationWrapper.value);
        return true;
    }

    return false;
}

void VulkanDescriptorPool::Reset() {
    vk::Result resetResult = m_handle.reset({});
}

VulkanDescriptorPool* VulkanDescriptorPool::Create(const VulkanDescriptorPoolCreateInfo &createInfo,
                                                   InOutCreateParams<Photon::Result> *inOutCreateParams) {
    vk::DescriptorPoolCreateInfo vulkanCreateInfo{};
    if (!createInfo.m_useBump)
        vulkanCreateInfo.flags |= vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;

    vulkanCreateInfo.poolSizeCount = createInfo.m_descriptorPoolSizes->size();
    vulkanCreateInfo.pPoolSizes = createInfo.m_descriptorPoolSizes->data();
    vulkanCreateInfo.maxSets = createInfo.m_maxSize;

    vk::ResultValue<vk::raii::DescriptorPool> descriptorPoolWrapper = createInfo.m_vulkanDevice->GetHandle().createDescriptorPool(vulkanCreateInfo);
    if (descriptorPoolWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanDescriptorPool* instance = Photon::AllocateObject<VulkanDescriptorPool>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_handle = std::move(descriptorPoolWrapper.value);
    instance->m_useBump = createInfo.m_useBump;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void VulkanDescriptorPool::ReturnDescriptorSets(const std::vector<vk::DescriptorSet> &descriptorSets) {
    if (m_useBump)
        return;

    vk::Result freeResult = m_vulkanDevice->GetRawHandle().freeDescriptorSets(*m_handle, descriptorSets.size(), descriptorSets.data());
}

VulkanDescriptorPool* VulkanDescriptorPoolAllocator::CreateChunk() {
    std::vector<vk::DescriptorPoolSize> adjustedDescriptorPoolSizes = m_typesHandle->GetDescriptorPoolSizes();
    for (vk::DescriptorPoolSize& poolSize : adjustedDescriptorPoolSizes)
        poolSize.descriptorCount *= m_maxSize;

    VulkanDescriptorPoolCreateInfo createInfo{};
    createInfo.m_vulkanDevice = m_vulkanDevice;
    createInfo.m_descriptorPoolSizes = &adjustedDescriptorPoolSizes;
    createInfo.m_useBump = true;
    createInfo.m_maxSize = m_maxSize;
    return VulkanDescriptorPool::Create(createInfo);
}

VulkanDescriptorPoolAllocator::VulkanDescriptorPoolAllocator(const VulkanDescriptorPoolAllocatorCreateInfo &createInfo)
: m_vulkanDevice(createInfo.m_vulkanDevice), m_typesHandle(createInfo.m_typesHandle), m_maxSize(createInfo.m_maxSize) {}
