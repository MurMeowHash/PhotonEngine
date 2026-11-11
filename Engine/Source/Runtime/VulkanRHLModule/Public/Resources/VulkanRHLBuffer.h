#pragma once

#include "VulkanRHLResourceDefinitions.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "ObjectFunc.h"
#include "VulkanBuffer.h"
#include "VulkanBufferAllocator.h"
#include "BufferUpdateStrategy/IVulkanRHLBufferUpdateStrategy.h"
#include "VulkanRHLResource.h"

class VulkanDevice;
class VulkanRHLCommandWorkContext;

struct RHLBufferCreateInfo {
    uint64_t m_size;
    uint64_t m_elementSize;
    VulkanRHLBufferUpdateFrequency m_updateFrequency;
    VulkanRHLBufferUsage m_usage;
};

struct VulkanRHLBufferCreateInfo {
    VulkanDevice* m_vulkanDevice;
    RHLBufferCreateInfo m_rhlInfo;
};

class VulkanRHLBuffer : public VulkanRHLResource {
public:
    ~VulkanRHLBuffer() override;
    static VulkanRHLBuffer* Create(const VulkanRHLBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    void* BeginWrite(VulkanRHLCommandWorkContext* workContext, uint64_t writeOffset, uint64_t writeSize);
    void EndWrite(VulkanRHLCommandWorkContext* workContext);
    void Clear();
    [[nodiscard]] uint64_t GetSize() const;
    [[nodiscard]] VulkanBufferSlice GetBackingHandle() const;
    [[nodiscard]] uint64_t GetElementSize() const;

private:
    VulkanDevice* m_vulkanDevice = nullptr;
    uint64_t m_size{};
    uint64_t m_elementSize{};
    VulkanRHLBufferUsage m_usage{};
    VulkanRHLBufferUpdateFrequency m_updateFrequency{};
    VulkanBufferSliceAllocation m_activeBufferAllocation{};

    IVulkanRHLBufferUpdateStrategy* m_bufferUpdateStrategy = nullptr;

    vk::MemoryPropertyFlags m_cachedVulkanMemoryProperties{};
    vk::BufferUsageFlags m_cachedVulkanBufferUsage{};

    ObjectFunc<VulkanRHLBuffer, VulkanBufferSliceAllocation> m_bufferSliceAllocationFunc{this, &VulkanRHLBuffer::AllocateBufferSlice};

    void ResolveBufferFlagsFromUpdateFrequency(VulkanRHLBufferUpdateFrequency updateFrequency);
    void CreateUpdateStrategy();
    VulkanBufferSliceAllocation AllocateBufferSlice();
};

struct RHLUniformBufferCreateInfo {
    VulkanRHLBufferUpdateFrequency m_updateFrequency;
};

struct VulkanRHLUniformBufferCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanRHLUniformBufferLayout* m_bufferLayout;
    RHLUniformBufferCreateInfo m_rhlInfo;
};

class VulkanRHLUniformBuffer {
public:
    ~VulkanRHLUniformBuffer();
    static VulkanRHLUniformBuffer* Create(const VulkanRHLUniformBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void Write(VulkanRHLCommandWorkContext* workContext, const void* data);
    void Clear();
    [[nodiscard]] VulkanBufferSlice GetBackingHandle() const;
    [[nodiscard]] const VulkanRHLUniformBufferLayout* GetBufferLayout() const;

private:
    VulkanDevice* m_vulkanDevice = nullptr;
    const VulkanRHLUniformBufferLayout* m_bufferLayout = nullptr;
    VulkanRHLBufferUpdateFrequency m_updateFrequency{};

    VulkanBufferSliceAllocation m_activeBufferAllocation{};
    IVulkanRHLBufferUpdateStrategy* m_bufferUpdateStrategy = nullptr;

    vk::MemoryPropertyFlags m_cachedVulkanMemoryProperties{};
    vk::BufferUsageFlags m_cachedVulkanBufferUsage{};

    ObjectFunc<VulkanRHLUniformBuffer, VulkanBufferSliceAllocation> m_bufferSliceAllocationFunc{this, &VulkanRHLUniformBuffer::AllocateBufferSlice};

    void ResolveBufferFlagsFromUpdateFrequency(VulkanRHLBufferUpdateFrequency updateFrequency);
    void CreateUpdateStrategy();
    VulkanBufferSliceAllocation AllocateBufferSlice();
};