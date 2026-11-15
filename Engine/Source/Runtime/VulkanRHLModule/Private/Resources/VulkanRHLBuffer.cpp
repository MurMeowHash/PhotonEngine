#include "../../Public/Resources/VulkanRHLBuffer.h"
#include "VulkanRHLCommandWorkContext.h"
#include "Device/VulkanDevice.h"
#include "Resources/BufferUpdateStrategy/VulkanRHLBufferStagedUpdateStrategy.h"
#include "ObjectFunc.h"
#include "Resources/BufferUpdateStrategy/VulkanRHLBufferBumpUpdateStrategy.h"

VulkanRHLBuffer::~VulkanRHLBuffer() {
    Clear();
    delete m_bufferUpdateStrategy;
}

VulkanRHLBuffer* VulkanRHLBuffer::Create(const VulkanRHLBufferCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLBuffer* instance = Photon::AllocateObject<VulkanRHLBuffer>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_size = createInfo.m_rhlInfo.m_size;
    instance->m_elementSize = createInfo.m_rhlInfo.m_elementSize;
    instance->m_usage = createInfo.m_rhlInfo.m_usage;
    instance->m_updateFrequency = createInfo.m_rhlInfo.m_updateFrequency;
    instance->ResolveBufferFlagsFromUpdateFrequency(createInfo.m_rhlInfo.m_updateFrequency);
    instance->m_cachedVulkanBufferUsage |= Photon::Vulkan::RHLBufferUsageToVulkan(createInfo.m_rhlInfo.m_usage);
    instance->CreateUpdateStrategy();
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void* VulkanRHLBuffer::BeginWrite(VulkanRHLCommandWorkContext *workContext, uint64_t writeOffset, uint64_t writeSize) {
    VulkanRHLBufferUpdateContext updateContext{
        m_vulkanDevice,
        &m_activeBufferAllocation,
        workContext,
        m_bufferSliceAllocationFunc,
        m_usage
    };

    return m_bufferUpdateStrategy->BeginWrite(updateContext, writeOffset, writeSize);
}

void VulkanRHLBuffer::EndWrite(VulkanRHLCommandWorkContext *workContext) {
    VulkanRHLBufferUpdateContext updateContext{
        m_vulkanDevice,
        &m_activeBufferAllocation,
        workContext,
        m_bufferSliceAllocationFunc,
        m_usage
    };

    m_bufferUpdateStrategy->EndWrite(updateContext);
}

void VulkanRHLBuffer::Clear() {
    if (!m_activeBufferAllocation.IsValid() || m_updateFrequency == VulkanRHLBufferUpdateFrequency::Volatile)
        return;

    m_vulkanDevice->GetDeferredDeletionQueue()->Enqueue(
        VulkanDDQEntry(StaticDelegate([device = m_vulkanDevice, outdatedAllocation = m_activeBufferAllocation]() mutable {
            device->GetPermanentBufferAllocator()->FreeBuffer(outdatedAllocation);
    })));

    m_activeBufferAllocation.Invalidate();
}

uint64_t VulkanRHLBuffer::GetSize() const {
    return m_size;
}

VulkanBufferSlice VulkanRHLBuffer::GetBackingHandle() const {
    return m_activeBufferAllocation.m_bufferSlice;
}

uint64_t VulkanRHLBuffer::GetElementSize() const {
    return m_elementSize;
}

void VulkanRHLBuffer::ResolveBufferFlagsFromUpdateFrequency(VulkanRHLBufferUpdateFrequency updateFrequency) {
    switch (updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_cachedVulkanMemoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
            m_cachedVulkanBufferUsage = vk::BufferUsageFlagBits::eTransferDst;
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_cachedVulkanMemoryProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
            break;
        default:
            throw std::runtime_error("");
    }
}

void VulkanRHLBuffer::CreateUpdateStrategy() {
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_bufferUpdateStrategy = new VulkanRHLBufferStagedUpdateStrategy();
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_bufferUpdateStrategy = new VulkanRHLBufferBumpUpdateStrategy();
            break;
        default:
            throw std::runtime_error("");
    }
}

VulkanBufferSliceAllocation VulkanRHLBuffer::AllocateBufferSlice() {
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            return m_vulkanDevice->GetPermanentBufferAllocator()->AllocateBuffer(m_size, m_cachedVulkanMemoryProperties, m_cachedVulkanBufferUsage);
        case VulkanRHLBufferUpdateFrequency::Volatile:
            return m_vulkanDevice->GetTemporaryBufferAllocator()->AllocateBuffer(m_size, m_cachedVulkanBufferUsage);
        default:
            throw std::runtime_error("");
    }
}

VulkanRHLUniformBuffer::~VulkanRHLUniformBuffer() {
    Clear();
    delete m_bufferUpdateStrategy;
}

VulkanRHLUniformBuffer* VulkanRHLUniformBuffer::Create(const VulkanRHLUniformBufferCreateInfo &createInfo,
                                                       InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLUniformBuffer* instance = Photon::AllocateObject<VulkanRHLUniformBuffer>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_bufferLayout = createInfo.m_bufferLayout;
    instance->m_updateFrequency = createInfo.m_rhlInfo.m_updateFrequency;
    instance->ResolveBufferFlagsFromUpdateFrequency(createInfo.m_rhlInfo.m_updateFrequency);
    instance->m_cachedVulkanBufferUsage |= Photon::Vulkan::RHLBufferUsageToVulkan(VulkanRHLBufferUsage::UniformBuffer);
    instance->CreateUpdateStrategy();
    instance->m_resourceTable.resize(createInfo.m_bufferLayout->m_resources.size(), nullptr);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void VulkanRHLUniformBuffer::Write(VulkanRHLCommandWorkContext *workContext, const void *data,
    const VulkanRHLUniformResourceTableWrite& resourceTableWrite) {
    assert(data != nullptr || m_bufferLayout->m_constantBufferSize == 0);

    if (data) {
        VulkanRHLBufferUpdateContext updateContext{
            m_vulkanDevice,
            &m_activeBufferAllocation,
            workContext,
            m_bufferSliceAllocationFunc,
            VulkanRHLBufferUsage::UniformBuffer
        };

        void* writeDest = m_bufferUpdateStrategy->BeginWrite(updateContext, 0, m_bufferLayout->m_constantBufferSize);
        memcpy(writeDest, data, m_bufferLayout->m_constantBufferSize);
        m_bufferUpdateStrategy->EndWrite(updateContext);
    }

    m_resourceTable = resourceTableWrite.GetResources();
}

void VulkanRHLUniformBuffer::Clear() {
    if (!m_activeBufferAllocation.IsValid() || m_updateFrequency == VulkanRHLBufferUpdateFrequency::Volatile)
        return;

    m_vulkanDevice->GetDeferredDeletionQueue()->Enqueue(
        VulkanDDQEntry(StaticDelegate([device = m_vulkanDevice, outdatedAllocation = m_activeBufferAllocation]() mutable {
            device->GetPermanentBufferAllocator()->FreeBuffer(outdatedAllocation);
    })));

    m_activeBufferAllocation.Invalidate();
}

VulkanBufferSlice VulkanRHLUniformBuffer::GetBackingHandle() const {
    return m_activeBufferAllocation.m_bufferSlice;
}

const VulkanRHLUniformBufferLayout * VulkanRHLUniformBuffer::GetBufferLayout() const {
    return m_bufferLayout;
}

void VulkanRHLUniformBuffer::ResolveBufferFlagsFromUpdateFrequency(VulkanRHLBufferUpdateFrequency updateFrequency) {
    switch (updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_cachedVulkanMemoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
            m_cachedVulkanBufferUsage = vk::BufferUsageFlagBits::eTransferDst;
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_cachedVulkanMemoryProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
            break;
        default:
            throw std::runtime_error("");
    }
}

void VulkanRHLUniformBuffer::CreateUpdateStrategy() {
    //For now duplicates VulkanRHLBuffer update strategies, but in the future prefer static address strategy for dynamic path
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_bufferUpdateStrategy = new VulkanRHLBufferStagedUpdateStrategy();
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_bufferUpdateStrategy = new VulkanRHLBufferBumpUpdateStrategy();
            break;
        default:
            throw std::runtime_error("");
    }
}

VulkanBufferSliceAllocation VulkanRHLUniformBuffer::AllocateBufferSlice() {
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            return m_vulkanDevice->GetPermanentBufferAllocator()->AllocateBuffer(m_bufferLayout->m_constantBufferSize,
                m_cachedVulkanMemoryProperties, m_cachedVulkanBufferUsage);
        case VulkanRHLBufferUpdateFrequency::Volatile:
            return m_vulkanDevice->GetTemporaryBufferAllocator()->AllocateBuffer(m_bufferLayout->m_constantBufferSize,
                m_cachedVulkanBufferUsage);
        default:
            throw std::runtime_error("");
    }
}
