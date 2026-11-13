#include "../../Public/Descriptors/VulkanDescriptorSetWriter.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include "Resources/VulkanBuffer.h"
#include "Device/VulkanDevice.h"
#include "VulkanUtils.h"
#include "Resources/VulkanImageView.h"

void VulkanDescriptorSetWriter::AssignDescriptorSetLayout(const VulkanDescriptorSetLayout *descriptorSetLayout) {
    m_writes.clear();
    m_bufferInfos.clear();
    m_imageInfos.clear();
    m_writes.resize(descriptorSetLayout->GetBindingsCount());
    m_bufferInfos.resize(descriptorSetLayout->GetBufferBindingsCount());
    m_imageInfos.resize(descriptorSetLayout->GetImageBindingsCount());

    uint32_t bufferInfoIndex = 0, imageInfoIndex = 0;
    for (const vk::DescriptorSetLayoutBinding& binding : descriptorSetLayout->GetBindings()) {
        assert(binding.binding < m_writes.size());

        vk::WriteDescriptorSet& write = m_writes[binding.binding];
        write.dstBinding = binding.binding;
        write.dstArrayElement = 0;
        write.descriptorCount = binding.descriptorCount;
        write.descriptorType = binding.descriptorType;

        if (Vulkan::IsDescriptorBuffer(binding.descriptorType)) {
            write.pBufferInfo = &m_bufferInfos[bufferInfoIndex];
            ++bufferInfoIndex;
        }
        else if (Vulkan::IsDescriptorImage(binding.descriptorType)) {
            write.pImageInfo = &m_imageInfos[imageInfoIndex];
            ++imageInfoIndex;
        }
    }

    m_descriptorSetLayout = descriptorSetLayout;
}

const VulkanDescriptorSetLayout* VulkanDescriptorSetWriter::GetAssignedDescriptorSetLayout() const {
    return m_descriptorSetLayout;
}

bool VulkanDescriptorSetWriter::WriteUniformBuffer(const VulkanBufferSlice &uniformBuffer, uint32_t bindingIndex) {
    assert(bindingIndex < m_writes.size());

    vk::WriteDescriptorSet& pendingWrite = m_writes[bindingIndex];
    vk::DescriptorBufferInfo& descBufferInfo = const_cast<vk::DescriptorBufferInfo&>(*pendingWrite.pBufferInfo);
    if (IsBufferEqualToDescWrite(uniformBuffer, descBufferInfo))
        return false;

    descBufferInfo.buffer = uniformBuffer.GetBuffer()->GetHandle();
    descBufferInfo.offset = uniformBuffer.GetOffset();
    descBufferInfo.range = uniformBuffer.GetSize();
    return true;
}

bool VulkanDescriptorSetWriter::WriteSampler(vk::Sampler sampler, uint32_t bindingIndex) {
    assert(bindingIndex < m_writes.size());

    vk::WriteDescriptorSet& pendingWrite = m_writes[bindingIndex];
    vk::DescriptorImageInfo& descImageInfo = const_cast<vk::DescriptorImageInfo&>(*pendingWrite.pImageInfo);
    if (sampler == descImageInfo.sampler)
        return false;

    descImageInfo.sampler = sampler;
    return true;
}

bool VulkanDescriptorSetWriter::WriteImageView(VulkanImageView *imageView, vk::ImageLayout layout, uint32_t bindingIndex) {
    assert(bindingIndex < m_writes.size());

    vk::WriteDescriptorSet& pendingWrite = m_writes[bindingIndex];
    vk::DescriptorImageInfo& descImageInfo = const_cast<vk::DescriptorImageInfo&>(*pendingWrite.pImageInfo);
    if (imageView->GetHandle() == descImageInfo.imageView && layout == descImageInfo.imageLayout)
        return false;

    descImageInfo.imageView = imageView->GetHandle();
    descImageInfo.imageLayout = layout;
    return true;
}

void VulkanDescriptorSetWriter::Commit(VulkanDevice* vulkanDevice, vk::DescriptorSet descriptorSet) {
    for (vk::WriteDescriptorSet& write : m_writes)
        write.dstSet = descriptorSet;

    vulkanDevice->GetHandle().updateDescriptorSets(m_writes, {});
}

bool VulkanDescriptorSetWriter::IsBufferEqualToDescWrite(const VulkanBufferSlice &bufferSlice, const vk::DescriptorBufferInfo &descBufferInfo) {
    return descBufferInfo.buffer == bufferSlice.GetBuffer()->GetHandle()
    && descBufferInfo.offset == bufferSlice.GetOffset()
    && descBufferInfo.range == bufferSlice.GetSize();
}
