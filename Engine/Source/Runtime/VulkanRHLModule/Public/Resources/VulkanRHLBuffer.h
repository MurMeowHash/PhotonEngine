#pragma once

#include "VulkanRHLResourceDefinitions.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "ObjectFunc.h"
#include "VulkanBuffer.h"
#include "VulkanBufferAllocator.h"
#include "BufferUpdateStrategy/IVulkanRHLBufferUpdateStrategy.h"
#include "VulkanRHLResource.h"
#include "ShaderUniformStruct.h"
#include "VulkanRHLTexture.h"
#include "VulkanRHLSampler.h"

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

class VulkanRHLBuffer : public VulkanRHLViewableResource {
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

template<LayoutableUniformStruct TUniformStruct>
class VulkanRHLUniformResourceTableWrite {
public:
    VulkanRHLUniformResourceTableWrite() {
        m_resourceWrites.resize(TUniformStruct::GetBufferLayout()->m_resources.size());
    }

    void WriteTexture(std::string_view memberName, VulkanRHLTexture* rhlTexture) {
        WriteResource(memberName, rhlTexture, VulkanRHLUniformBufferMemberType::Texture);
    }

    void WriteSampler(std::string_view memberName, VulkanRHLSampler* rhlSampler) {
        WriteResource(memberName, rhlSampler, VulkanRHLUniformBufferMemberType::Sampler);
    }

    [[nodiscard]] const std::vector<VulkanRHLResource*>& GetResourceWrites() const {
        return m_resourceWrites;
    }

private:
    std::vector<VulkanRHLResource*> m_resourceWrites;

    void WriteResource(std::string_view memberName, VulkanRHLResource* rhlResource, VulkanRHLUniformBufferMemberType resourceType) {
        const VulkanRHLUniformBufferLayout* bufferLayout = TUniformStruct::GetBufferLayout();
        uint32_t resourceIndex{};
        const bool isMemberFound = bufferLayout->TryFindResourceMemberIndex(memberName, resourceIndex);
        assert(isMemberFound);
        assert(bufferLayout->m_resources[resourceIndex].m_type == resourceType);
        m_resourceWrites[resourceIndex] = rhlResource;
    }
};

class VulkanRHLUniformBuffer : public VulkanRHLViewableResource {
public:
    ~VulkanRHLUniformBuffer() override;
    static VulkanRHLUniformBuffer* Create(const VulkanRHLUniformBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void Write(VulkanRHLCommandWorkContext* workContext, const void* data,
        const std::vector<VulkanRHLResource*>& resourcesData);
    void Clear();
    [[nodiscard]] VulkanBufferSlice GetBackingHandle() const;
    [[nodiscard]] const VulkanRHLUniformBufferLayout* GetBufferLayout() const;

    [[nodiscard]] VulkanRHLResource* GetResourceFromTable(uint32_t subUniformIndex) const {
        assert(subUniformIndex < m_resourceTable.size());
        return m_resourceTable[subUniformIndex];
    }

private:
    VulkanDevice* m_vulkanDevice = nullptr;
    const VulkanRHLUniformBufferLayout* m_bufferLayout = nullptr;
    VulkanRHLBufferUpdateFrequency m_updateFrequency{};

    VulkanBufferSliceAllocation m_activeBufferAllocation{};
    IVulkanRHLBufferUpdateStrategy* m_bufferUpdateStrategy = nullptr;

    vk::MemoryPropertyFlags m_cachedVulkanMemoryProperties{};
    vk::BufferUsageFlags m_cachedVulkanBufferUsage{};
    std::vector<VulkanRHLResource*> m_resourceTable;

    ObjectFunc<VulkanRHLUniformBuffer, VulkanBufferSliceAllocation> m_bufferSliceAllocationFunc{this, &VulkanRHLUniformBuffer::AllocateBufferSlice};

    void ResolveBufferFlagsFromUpdateFrequency(VulkanRHLBufferUpdateFrequency updateFrequency);
    void CreateUpdateStrategy();
    VulkanBufferSliceAllocation AllocateBufferSlice();
};