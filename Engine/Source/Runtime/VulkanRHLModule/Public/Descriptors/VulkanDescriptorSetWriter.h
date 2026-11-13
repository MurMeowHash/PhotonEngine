#pragma once

#include <cstdint>
#include <vector>
#include <vulkan/vulkan.hpp>

class VulkanBufferSlice;
class VulkanDescriptorSetLayout;
class VulkanDevice;
class VulkanImageView;

class VulkanDescriptorSetWriter {
public:
    void AssignDescriptorSetLayout(const VulkanDescriptorSetLayout* descriptorSetLayout);
    [[nodiscard]] const VulkanDescriptorSetLayout* GetAssignedDescriptorSetLayout() const;
    bool WriteUniformBuffer(const VulkanBufferSlice& uniformBuffer, uint32_t bindingIndex);
    bool WriteSampler(vk::Sampler sampler, uint32_t bindingIndex);
    bool WriteImageView(VulkanImageView* imageView, vk::ImageLayout layout, uint32_t bindingIndex);
    void Commit(VulkanDevice* vulkanDevice, vk::DescriptorSet descriptorSet);
private:
    std::vector<vk::WriteDescriptorSet> m_writes;
    std::vector<vk::DescriptorBufferInfo> m_bufferInfos;
    std::vector<vk::DescriptorImageInfo> m_imageInfos;

    const VulkanDescriptorSetLayout* m_descriptorSetLayout = nullptr;

    [[nodiscard]] static bool IsBufferEqualToDescWrite(const VulkanBufferSlice& bufferSlice, const vk::DescriptorBufferInfo& descBufferInfo);
};