#pragma once

#include "VulkanRHLResourceDefinitions.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanBuffer.h"
#include "VulkanBufferAllocator.h"
#include "VulkanRHLBufferUpdateStrategy.h"
#include "VulkanRHLResource.h"
#include "ShaderUniformStruct.h"
#include "VulkanRHLTexture.h"
#include "VulkanRHLSampler.h"

namespace VulkanRHL {
    [[nodiscard]] inline bool RequiresPersistentMemory(VulkanRHLBufferUpdateFrequency updateFrequency) {
        return updateFrequency == VulkanRHLBufferUpdateFrequency::Static
            || updateFrequency == VulkanRHLBufferUpdateFrequency::Dynamic;
    }
}

namespace Vulkan {
    inline vk::BufferUsageFlags RHLBufferUsageToVulkan(VulkanRHLBufferUsage bufferUsage) {
        vk::BufferUsageFlags bufferUsageFlags{};

        if (IS_FLAG_SET(VulkanRHLBufferUsage::VertexBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eVertexBuffer;

        if (IS_FLAG_SET(VulkanRHLBufferUsage::IndexBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eIndexBuffer;

        if (IS_FLAG_SET(VulkanRHLBufferUsage::UniformBuffer, bufferUsage))
            bufferUsageFlags |= vk::BufferUsageFlagBits::eUniformBuffer;

        return bufferUsageFlags;
    }
}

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
    void* BeginWrite(VulkanRHLCommandWorkContext* workContext, const VulkanRHLBufferWriteInfo& writeInfo);
    void EndWrite(VulkanRHLCommandWorkContext* workContext, const VulkanRHLBufferWriteInfo& writeInfo);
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

    [[nodiscard]] static vk::MemoryPropertyFlags ResolveMemoryProperties(VulkanRHLBufferUpdateFrequency updateFrequency);
    void CreateUpdateStrategy();
};

struct RHLUniformBufferCreateInfo {
    VulkanRHLBufferUpdateFrequency m_updateFrequency;
};

struct RHLUniformBufferExplicitCreateInfo {
    VulkanRHLBufferUpdateFrequency m_updateFrequency;
    const VulkanRHLUniformBufferLayout* m_bufferLayout;
};

struct VulkanRHLUniformBufferCreateInfo {
    VulkanDevice* m_vulkanDevice;
    const VulkanRHLUniformBufferLayout* m_bufferLayout;
    RHLUniformBufferCreateInfo m_rhlInfo;
};

class VulkanRHLUniformResourceTableWrite {
public:
    VulkanRHLUniformResourceTableWrite() = default;
    explicit VulkanRHLUniformResourceTableWrite(const VulkanRHLUniformBufferLayout* bufferLayout)
    : m_bufferLayout(bufferLayout), m_resources(bufferLayout->m_resources.size(), nullptr) { }

    void WriteTexture(std::string_view memberName, VulkanRHLTexture* rhlTexture) {
        WriteResource(memberName, rhlTexture, VulkanRHLUniformBufferMemberType::Texture);
    }

    void WriteSampler(std::string_view memberName, VulkanRHLSampler* rhlSampler) {
        WriteResource(memberName, rhlSampler, VulkanRHLUniformBufferMemberType::Sampler);
    }

    [[nodiscard]] const VulkanRHLUniformBufferLayout* GetBufferLayout() const {
        return m_bufferLayout;
    }

    [[nodiscard]] const std::vector<VulkanRHLResource*>& GetResources() const {
        return m_resources;
    }

private:
    const VulkanRHLUniformBufferLayout* m_bufferLayout;
    std::vector<VulkanRHLResource*> m_resources;

    void WriteResource(std::string_view memberName, VulkanRHLResource* rhlResource, VulkanRHLUniformBufferMemberType resourceType) {
        uint32_t resourceIndex{};
        const bool isMemberFound = m_bufferLayout->TryFindResourceMemberIndex(memberName, resourceIndex);
        assert(isMemberFound);
        assert(m_bufferLayout->m_resources[resourceIndex].m_type == resourceType);
        m_resources[resourceIndex] = rhlResource;
    }
};

template<LayoutableUniformStruct TUniformStruct>
class VulkanRHLUniformResourceTableTypedWrite : public VulkanRHLUniformResourceTableWrite {
public:
    VulkanRHLUniformResourceTableTypedWrite()
    : VulkanRHLUniformResourceTableWrite(TUniformStruct::GetBufferLayout()) { }

    VulkanRHLUniformResourceTableTypedWrite(const VulkanRHLUniformResourceTableWrite& other)
    : VulkanRHLUniformResourceTableWrite(other) {
        assert(other.GetBufferLayout() == TUniformStruct::GetBufferLayout());
    }
};

class VulkanRHLUniformBuffer : public VulkanRHLViewableResource {
public:
    ~VulkanRHLUniformBuffer() override;
    static VulkanRHLUniformBuffer* Create(const VulkanRHLUniformBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    void Write(VulkanRHLCommandWorkContext* workContext, const void* data,
        const VulkanRHLUniformResourceTableWrite& resourceTableWrite);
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

    std::vector<VulkanRHLResource*> m_resourceTable;

    [[nodiscard]] static vk::MemoryPropertyFlags ResolveMemoryProperties(VulkanRHLBufferUpdateFrequency updateFrequency);
    void CreateUpdateStrategy();
};