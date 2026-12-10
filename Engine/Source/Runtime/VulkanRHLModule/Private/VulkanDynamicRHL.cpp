#include "../Public/VulkanDynamicRHL.h"
#include "BuildConfiguration.h"
#include "Configurations/VulkanDeviceConfiguration.h"
#include "Configurations/VulkanExtensionsConfiguration.h"
#include "Configurations/VulkanInstanceConfiguration.h"
#include "Device/VulkanDeviceProvider.h"
#include "Systems/VulkanRHLDDQProcessSystem.h"
#include "Systems/VulkanRHLInterruptProcessSystem.h"

VulkanDynamicRHL::~VulkanDynamicRHL() {
    for (const std::unique_ptr<IVulkanRHLSystem>& rhlSystem : m_rhlSystems)
        rhlSystem->Dispose();

    delete m_samplerCache;
    delete m_vertexLayoutCache;
    delete m_vulkanDevice;
    delete m_vulkanInstance;
}

VulkanRHLViewport* VulkanDynamicRHL::CreateRHLViewport(const RHLViewportCreateInfo &createInfo,
    InOutCreateParams<Photon::Result>* inOutCreateParams) const {
    VulkanRHLViewportCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.m_vulkanInstance = m_vulkanInstance;
    vulkanCreateInfo.m_vulkanDevice = m_vulkanDevice;
    vulkanCreateInfo.m_viewportInfo = createInfo;
    return VulkanRHLViewport::Create(vulkanCreateInfo, inOutCreateParams);
}

VulkanRHLBuffer * VulkanDynamicRHL::CreateRHLBuffer(const RHLBufferCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) const {
    VulkanRHLBufferCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.m_vulkanDevice = m_vulkanDevice;
    vulkanCreateInfo.m_rhlInfo = createInfo;
    return VulkanRHLBuffer::Create(vulkanCreateInfo, inOutCreateParams);
}

VulkanRHLUniformBuffer* VulkanDynamicRHL::CreateRHLUniformBuffer(const RHLUniformBufferExplicitCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) const {
    VulkanRHLUniformBufferCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.m_vulkanDevice = m_vulkanDevice;
    vulkanCreateInfo.m_rhlInfo.m_updateFrequency = createInfo.m_updateFrequency;
    vulkanCreateInfo.m_bufferLayout = createInfo.m_bufferLayout;
    return VulkanRHLUniformBuffer::Create(vulkanCreateInfo, inOutCreateParams);
}

VulkanRHLTexture* VulkanDynamicRHL::CreateRHLTexture(const RHLTextureCreateInfo &createInfo,
                                                     InOutCreateParams<Photon::Result> *inOutCreateParams) const {
    VulkanRHLTextureCreateInfo vulkanCreateInfo{m_vulkanDevice, createInfo};
    return VulkanRHLTexture::Create(vulkanCreateInfo, inOutCreateParams);
}

VulkanRHLSampler* VulkanDynamicRHL::PoolRHLSampler(const VulkanRHLSamplerDescriptor &desc) const {
    return m_samplerCache->GetOrCreate(desc);
}

void VulkanDynamicRHL::Tick() const {
    for (const std::unique_ptr<IVulkanRHLSystem>& rhlSystem : m_rhlSystems)
        rhlSystem->Tick();
}

VulkanDevice* VulkanDynamicRHL::GetVulkanDevice() const {
    return m_vulkanDevice;
}

VulkanInstance * VulkanDynamicRHL::GetVulkanInstance() const {
    return m_vulkanInstance;
}

VulkanRHLPendingTransition VulkanDynamicRHL::CreateTransition(const VulkanRHLResourceTransitionRequestBatch &transitionRequests) const {
    VulkanRHLPendingTransition pendingTransition{m_vulkanDevice, transitionRequests.GetSrcPipeline(), transitionRequests.GetDestPipeline()};

    for (const VulkanRHLTextureTransitionRequest& textureRequest: transitionRequests.GetTextureTransitionRequests()) {
        pendingTransition.CreateTexturePendingTransition(textureRequest);
    }

    return pendingTransition;
}

VulkanRHLVertexInput* VulkanDynamicRHL::CreateVertexInput(const VulkanRHLVertexInputCreateInfo &createInfo) const {
    VulkanRHLVertexInputInitializeInfo initializeInfo{PoolRHLVertexLayout(createInfo.m_vertexLayoutDescriptor), createInfo.m_vertexStreams};
    return new VulkanRHLVertexInput(initializeInfo);
}

VulkanRHLVertexLayout* VulkanDynamicRHL::PoolRHLVertexLayout(const VulkanRHLVertexLayoutDescriptor &desc) const {
    return m_vertexLayoutCache->GetOrCreate(desc);
}

const VulkanRHLFormatInfo& VulkanDynamicRHL::QueryTextureFormatInfo(VulkanRHLFormat rhlFormat, VulkanRHLTextureUsage rhlUsage) const {
    return m_vulkanDevice->QueryTextureFormatInfo(rhlFormat, rhlUsage);
}

Photon::Result VulkanDynamicRHL::Create([[maybe_unused]] const VulkanDynamicRHLCreateInfo &createInfo) {
    Photon::Result createResult = CreateVulkanInstance();
    if (createResult != Photon::Result::Success)
        return Photon::Result::UnknownFailure;

    createResult = CreateVulkanDevice();
    if (createResult != Photon::Result::Success)
        return Photon::Result::UnknownFailure;

    SetUpRHLSystems();
    for (const std::unique_ptr<IVulkanRHLSystem>& rhlSystem : m_rhlSystems)
        rhlSystem->Initialize(this);

    m_vertexLayoutCache = new VulkanRHLVertexLayoutCache();
    m_samplerCache = VulkanRHLSamplerCache::Create({m_vulkanDevice});
    return Photon::Result::Success;
}

Photon::Result VulkanDynamicRHL::CreateVulkanInstance() {
    using Photon::Core::Flags::operator|=;
    using Photon::Core::Flags::operator|;

    VulkanInstanceCreateInfo instanceCreateInfo{};
    instanceCreateInfo.m_requestedExtensions = Photon::Vulkan::ExtensionsConfiguration::g_instanceExtensions;
    instanceCreateInfo.m_requestedLayers = Photon::Vulkan::VulkanInstanceConfiguration::g_validationLayers;
    instanceCreateInfo.m_createFlags = VulkanInstanceCreateFlags::AllowDropLayers;
    if (Photon::BuildConfiguration::g_buildType == BuildType::Development)
        instanceCreateInfo.m_createFlags |= VulkanInstanceCreateFlags::UseDebug;

    InOutCreateParams<Photon::Result> inOutCreateParams{};
    m_vulkanInstance = VulkanInstance::Create(instanceCreateInfo, &inOutCreateParams);
    return inOutCreateParams.m_result;
}

Photon::Result VulkanDynamicRHL::CreateVulkanDevice() {
    using Photon::Core::Flags::operator|;

    vk::raii::PhysicalDevice suitableDevice = nullptr;
    if (!Photon::Vulkan::DeviceProvider::TryFindVulkanDevice(m_vulkanInstance->GetHandle(), 0,
        Photon::Vulkan::DeviceSearchFlags::AllowNonGpu | Photon::Vulkan::DeviceSearchFlags::RenderingOnly, &suitableDevice))
        return Photon::Result::UnknownFailure;

    VulkanDeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.m_physicalDevice = suitableDevice;
    deviceCreateInfo.m_requestedExtensions = Photon::Vulkan::ExtensionsConfiguration::g_deviceExtensions;
    deviceCreateInfo.m_requestedFeatures = Photon::Vulkan::DeviceConfiguration::g_deviceFeatures;
    deviceCreateInfo.m_requestedPipelines = VulkanRHLPipeline::Graphics;
    deviceCreateInfo.m_memoryProviderType = VulkanMemoryProviderType::Default;
    InOutCreateParams<Photon::Result> inOutCreateParams{};
    m_vulkanDevice = VulkanDevice::Create(deviceCreateInfo, &inOutCreateParams);
    return inOutCreateParams.m_result;
}

void VulkanDynamicRHL::SetUpRHLSystems() {
    AddRHLSystem<VulkanRHLInterruptProcessSystem>();
    AddRHLSystem<VulkanRHLDDQProcessSystem>();
}