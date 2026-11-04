#pragma once

#include <cstdint>
#include <vector>
#include <vulkan/vulkan.hpp>

class VulkanBufferSlice;
class VulkanDescriptorSetLayout;
class VulkanDevice;

class VulkanDescriptorSetWriter {
public:
    void AssignDescriptorSetLayout(const VulkanDescriptorSetLayout* descriptorSetLayout);
    [[nodiscard]] const VulkanDescriptorSetLayout* GetAssignedDescriptorSetLayout() const;
    bool WriteUniformBuffer(const VulkanBufferSlice& uniformBuffer, uint32_t bindingIndex);
    void Commit(VulkanDevice* vulkanDevice, vk::DescriptorSet descriptorSet);
private:
    std::vector<vk::WriteDescriptorSet> m_writes;
    std::vector<vk::DescriptorBufferInfo> m_bufferInfos;
    uint32_t m_curBufferInfoPtr{};

    const VulkanDescriptorSetLayout* m_descriptorSetLayout = nullptr;

    vk::DescriptorBufferInfo* GetFreeBufferInfo();

    [[nodiscard]] static bool IsBufferEqualToDescWrite(const VulkanBufferSlice& bufferSlice, const vk::DescriptorBufferInfo* descBufferInfo);
};