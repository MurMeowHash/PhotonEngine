#include "../../Public/Descriptors/VulkanDescriptorSetWriter.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include "Resources/VulkanBuffer.h"
#include "Device/VulkanDevice.h"

void VulkanDescriptorSetWriter::AssignDescriptorSetLayout(const VulkanDescriptorSetLayout *descriptorSetLayout) {
    m_writes.resize(descriptorSetLayout->GetBindingsCount());
    m_bufferInfos.resize(descriptorSetLayout->GetBufferBindingsCount());
    m_curBufferInfoPtr = 0;
    m_descriptorSetLayout = descriptorSetLayout;
}

const VulkanDescriptorSetLayout* VulkanDescriptorSetWriter::GetAssignedDescriptorSetLayout() const {
    return m_descriptorSetLayout;
}

bool VulkanDescriptorSetWriter::WriteUniformBuffer(const VulkanBufferSlice &uniformBuffer, uint32_t bindingIndex) {
    assert(bindingIndex < m_writes.size());

    vk::WriteDescriptorSet& pendingWrite = m_writes[bindingIndex];
    if (IsBufferEqualToDescWrite(uniformBuffer, pendingWrite.pBufferInfo))
        return false;

    vk::DescriptorBufferInfo* descBufferInfo = GetFreeBufferInfo();
    descBufferInfo->buffer = uniformBuffer.GetBuffer()->GetHandle();
    descBufferInfo->offset = uniformBuffer.GetOffset();
    descBufferInfo->range = uniformBuffer.GetSize();

    pendingWrite.dstBinding = bindingIndex;
    pendingWrite.dstArrayElement = 0;
    pendingWrite.descriptorCount = 1;
    pendingWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
    pendingWrite.pBufferInfo = descBufferInfo;

    return true;
}

void VulkanDescriptorSetWriter::Commit(VulkanDevice* vulkanDevice, vk::DescriptorSet descriptorSet) {
    for (vk::WriteDescriptorSet& write : m_writes)
        write.dstSet = descriptorSet;

    vulkanDevice->GetHandle().updateDescriptorSets(m_writes, {});
}

vk::DescriptorBufferInfo* VulkanDescriptorSetWriter::GetFreeBufferInfo() {
    assert(m_curBufferInfoPtr < m_bufferInfos.size());
    vk::DescriptorBufferInfo* bufferInfo = &m_bufferInfos[m_curBufferInfoPtr];
    ++m_curBufferInfoPtr;
    return bufferInfo;
}

bool VulkanDescriptorSetWriter::IsBufferEqualToDescWrite(const VulkanBufferSlice &bufferSlice, const vk::DescriptorBufferInfo *descBufferInfo) {
    return descBufferInfo != nullptr
    && descBufferInfo->buffer == bufferSlice.GetBuffer()->GetHandle()
    && bufferSlice.GetOffset() == descBufferInfo->offset
    && bufferSlice.GetSize() == descBufferInfo->range;
}
