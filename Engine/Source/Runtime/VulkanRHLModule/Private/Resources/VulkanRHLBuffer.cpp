#include "../../Public/Resources/VulkanRHLBuffer.h"
#include "VulkanRHLCommandWorkContext.h"
#include "Device/VulkanDevice.h"

VulkanRHLBuffer::~VulkanRHLBuffer() {
    m_bufferUpdateStrategy->ClearMemory(m_activeBufferAllocation);
    delete m_bufferUpdateStrategy;
}

VulkanRHLBuffer* VulkanRHLBuffer::Create(const VulkanRHLBufferCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    assert(createInfo.m_rhlInfo.m_updateFrequency != VulkanRHLBufferUpdateFrequency::None);
    VulkanRHLBuffer* instance = Photon::AllocateObject<VulkanRHLBuffer>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_size = createInfo.m_rhlInfo.m_size;
    instance->m_elementSize = createInfo.m_rhlInfo.m_elementSize;
    instance->m_usage = createInfo.m_rhlInfo.m_usage;
    instance->m_updateFrequency = createInfo.m_rhlInfo.m_updateFrequency;
    instance->CreateUpdateStrategy();
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void* VulkanRHLBuffer::BeginWrite(VulkanRHLCommandWorkContext *workContext, const VulkanRHLBufferWriteInfo& writeInfo) {
    VulkanRHLBufferUpdateContext updateContext{
        &m_activeBufferAllocation,
        workContext,
        m_size
    };

    return m_bufferUpdateStrategy->BeginWrite(updateContext, writeInfo);
}

void VulkanRHLBuffer::EndWrite(VulkanRHLCommandWorkContext *workContext, const VulkanRHLBufferWriteInfo& writeInfo) {
    VulkanRHLBufferUpdateContext updateContext{
        &m_activeBufferAllocation,
        workContext,
        m_size
    };

    m_bufferUpdateStrategy->EndWrite(updateContext, writeInfo);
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

vk::MemoryPropertyFlags VulkanRHLBuffer::ResolveMemoryProperties(VulkanRHLBufferUpdateFrequency updateFrequency) {
    switch (updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            return vk::MemoryPropertyFlagBits::eDeviceLocal;
        case VulkanRHLBufferUpdateFrequency::Volatile:
        case VulkanRHLBufferUpdateFrequency::Dynamic:
            return vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
        default:
            throw std::runtime_error("");
    }
}

void VulkanRHLBuffer::CreateUpdateStrategy() {
    VulkanRHLBufferUpdateStrategyCreateInfo createInfo{m_vulkanDevice, ResolveMemoryProperties(m_updateFrequency), m_usage};
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_bufferUpdateStrategy = new VulkanRHLBufferStagedUpdateStrategy(createInfo);
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_bufferUpdateStrategy = new VulkanRHLBufferBumpUpdateStrategy(createInfo);
            break;
        case VulkanRHLBufferUpdateFrequency::Dynamic:
            m_bufferUpdateStrategy = new VulkanRHLBufferRenameUpdateStrategy(createInfo);
            break;
        default:
            throw std::runtime_error("");
    }
}

VulkanRHLUniformBuffer::~VulkanRHLUniformBuffer() {
    m_bufferUpdateStrategy->ClearMemory(m_activeBufferAllocation);
    delete m_bufferUpdateStrategy;
}

VulkanRHLUniformBuffer* VulkanRHLUniformBuffer::Create(const VulkanRHLUniformBufferCreateInfo &createInfo,
                                                       InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanRHLUniformBuffer* instance = Photon::AllocateObject<VulkanRHLUniformBuffer>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_bufferLayout = createInfo.m_bufferLayout;
    instance->m_updateFrequency = createInfo.m_rhlInfo.m_updateFrequency;
    instance->CreateUpdateStrategy();
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void VulkanRHLUniformBuffer::Write(VulkanRHLCommandWorkContext *workContext, const void *data,
    const VulkanRHLUniformResourceTableWrite& resourceTableWrite) {
    assert(data != nullptr || m_bufferLayout->m_constantBufferSize == 0);

    if (data) {
        VulkanRHLBufferUpdateContext updateContext{
            &m_activeBufferAllocation,
            workContext,
            m_bufferLayout->m_constantBufferSize
        };

        VulkanRHLBufferWriteInfo writeInfo{0, m_bufferLayout->m_constantBufferSize};
        void* writeDest = m_bufferUpdateStrategy->BeginWrite(updateContext, writeInfo);
        memcpy(writeDest, data, m_bufferLayout->m_constantBufferSize);
        m_bufferUpdateStrategy->EndWrite(updateContext, writeInfo);
    }

    m_resourceTable = resourceTableWrite.GetResources();
}

VulkanBufferSlice VulkanRHLUniformBuffer::GetBackingHandle() const {
    return m_activeBufferAllocation.m_bufferSlice;
}

const VulkanRHLUniformBufferLayout * VulkanRHLUniformBuffer::GetBufferLayout() const {
    return m_bufferLayout;
}

vk::MemoryPropertyFlags VulkanRHLUniformBuffer::ResolveMemoryProperties(VulkanRHLBufferUpdateFrequency updateFrequency) {
    //TODO: Prefer ReBAR memory and fallback to default
    switch (updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            return vk::MemoryPropertyFlagBits::eDeviceLocal;
        case VulkanRHLBufferUpdateFrequency::Volatile:
        case VulkanRHLBufferUpdateFrequency::Dynamic:
            return vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
        default:
            throw std::runtime_error("");
    }
}

void VulkanRHLUniformBuffer::CreateUpdateStrategy() {
    VulkanRHLBufferUpdateStrategyCreateInfo createInfo{m_vulkanDevice, ResolveMemoryProperties(m_updateFrequency), VulkanRHLBufferUsage::UniformBuffer};
    switch (m_updateFrequency) {
        case VulkanRHLBufferUpdateFrequency::Static:
            m_bufferUpdateStrategy = new VulkanRHLBufferStagedUpdateStrategy(createInfo);
            break;
        case VulkanRHLBufferUpdateFrequency::Volatile:
            m_bufferUpdateStrategy = new VulkanRHLBufferBumpUpdateStrategy(createInfo);
            break;
        case VulkanRHLBufferUpdateFrequency::Dynamic:
            m_bufferUpdateStrategy = new VulkanRHLBufferRenameUpdateStrategy(createInfo);
            break;
        default:
            throw std::runtime_error("");
    }
}
