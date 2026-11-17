#pragma once

#include <cstdint>
#include "Resources/VulkanRHLResourceDefinitions.h"
#include "Resources/VulkanStagingBufferAllocator.h"

class VulkanRHLCommandWorkContext;
class VulkanDevice;
struct VulkanBufferSliceAllocation;

struct VulkanRHLBufferUpdateContext {
    VulkanBufferSliceAllocation* m_bufferAllocation;
    VulkanRHLCommandWorkContext* m_workContext;
    vk::DeviceSize m_bufferSize;
};

struct VulkanRHLBufferUpdateStrategyCreateInfo {
    VulkanDevice* m_vulkanDevice;
    vk::MemoryPropertyFlags m_bufferMemoryProperties;
    VulkanRHLBufferUsage m_bufferUsage;
};

struct VulkanRHLBufferWriteInfo {
    uint64_t m_writeOffset;
    uint64_t m_writeSize;
};

class IVulkanRHLBufferUpdateStrategy {
public:
    virtual ~IVulkanRHLBufferUpdateStrategy() = default;
    virtual void* BeginWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) = 0;
    virtual void EndWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) = 0;
    virtual void ClearMemory(VulkanBufferSliceAllocation& bufferSliceAllocation) = 0;
};

class VulkanRHLBufferUpdateStrategy : public IVulkanRHLBufferUpdateStrategy {
public:
    void ClearMemory(VulkanBufferSliceAllocation& bufferSliceAllocation) override;

public:
    VulkanRHLBufferUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo& createInfo,
                                  bool requiresPermanentAllocation, vk::BufferUsageFlags requiredUsageFlags);

protected:
    VulkanDevice* m_vulkanDevice;
    VulkanRHLBufferUsage m_bufferUsage;
    [[nodiscard]] VulkanBufferSliceAllocation AllocateBufferSlice(vk::DeviceSize bufferSize) const;

private:
    vk::MemoryPropertyFlags m_bufferMemoryProperties;

    bool m_requiresPermanentAllocation{};
    vk::BufferUsageFlags m_nativeBufferUsageFlags{};
};

struct VulkanRHLBufferPendingWrite {
    VulkanStagingBufferAllocation m_stagingBufferAllocation;

    [[nodiscard]] bool IsValid() const {
        return m_stagingBufferAllocation.IsValid();
    }

    void Invalidate() {
        m_stagingBufferAllocation.Invalidate();
    }
};

class VulkanRHLBufferStagedUpdateStrategy final : public VulkanRHLBufferUpdateStrategy {
public:
    explicit VulkanRHLBufferStagedUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo& createInfo);
    void* BeginWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;
    void EndWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;

private:
    VulkanRHLBufferPendingWrite m_pendingWrite{};
};

class VulkanRHLBufferBumpUpdateStrategy final : public VulkanRHLBufferUpdateStrategy {
public:
    explicit VulkanRHLBufferBumpUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo& createInfo);
    void* BeginWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;
    void EndWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;
};

class VulkanRHLBufferRenameUpdateStrategy final : public VulkanRHLBufferUpdateStrategy {
public:
    explicit VulkanRHLBufferRenameUpdateStrategy(const VulkanRHLBufferUpdateStrategyCreateInfo& createInfo);
    void* BeginWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;
    void EndWrite(const VulkanRHLBufferUpdateContext& updateContext, const VulkanRHLBufferWriteInfo& writeInfo) override;
};
