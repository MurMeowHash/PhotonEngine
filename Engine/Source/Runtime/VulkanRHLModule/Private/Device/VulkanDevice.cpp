#include "../../Public/Device/VulkanDevice.h"
#include "CoreUtils.h"
#include "Allocator.h"
#include "Memory/VulkanDeviceMemoryProviderFactory.h"
#include "Memory/Configurations/VulkanAllocationConfiguration.h"
#include "Configurations/VulkanResourceConfiguration.h"
#include "Synchronization/VulkanTimelineSemaphore.h"
#include "VulkanUtils.h"
#include <vulkan/vulkan_format_traits.hpp>

#define QUERY_FEATURE_SUPPORT_SAFE(featureType, featureName, deviceFeatureInfo, deviceApiVersion, featuresApiVersion)   \
    deviceApiVersion < featuresApiVersion ? vk::False : deviceFeatureInfo.get<featureType>().featureName

#define ADD_FEATURE_TO_CHAIN_SAFE(featureChainEnd, features, deviceApiVersion, featuresApiVersion)                      \
    if(deviceApiVersion >= featuresApiVersion) {                                                                        \
        *featureChainEnd = &features;                                                                                   \
        featureChainEnd = &features.pNext;                                                                              \
    }

#define APPEND_FORMAT_FEATURE_IF_SUPPORTED_AND_NOT_COMPLETED(formatProperties, providerType, rhlFeature, vulkanFeature, formatInfo) \
    if(!formatInfo[VulkanFormatFeatureProviderType::providerType].m_supported) {                                                    \
        if((formatProperties.providerType & vulkanFeature) == vulkanFeature)                                                        \
            ADD_FLAG(formatInfo[VulkanFormatFeatureProviderType::providerType].m_features, rhlFeature);                             \
    }

VulkanDevice::~VulkanDevice() {
    for (std::pair<const VulkanRHLPipeline, VulkanQueue *>& queue: m_deviceQueues) {
        delete queue.second;
    }

    delete m_temporaryDescriptorSetAllocatorPool;
    delete m_stagingBufferAllocator;
    delete m_permanentBufferAllocator;
    delete m_temporaryBufferAllocator;
    delete m_gfxPipelineProvider;
    delete m_pipelineLayoutCache;
    delete m_descriptorSetLayoutCache;
    delete m_deferredDeletionQueue;
    delete m_memoryProvider;

    delete m_binarySemaphorePool;
    delete m_workAllocatorPool;
}

bool VulkanDevice::TryGetAvailableExtensions(std::vector<vk::ExtensionProperties> &availableExtensions) const {
    vk::ResultValue<std::vector<vk::ExtensionProperties>> supportedDeviceExtensions = m_physicalDevice.enumerateDeviceExtensionProperties();
    if (supportedDeviceExtensions.result != vk::Result::eSuccess)
        return false;

    availableExtensions = supportedDeviceExtensions.value;
    return true;
}

VulkanDevice* VulkanDevice::Create(const VulkanDeviceCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    using Photon::Core::Flags::operator|;

    VulkanDevice* instance = Photon::AllocateObject<VulkanDevice>(inOutCreateParams);
    instance->m_physicalDevice = createInfo.m_physicalDevice;
    instance->m_cachedProperties = createInfo.m_physicalDevice.getProperties2();
    instance->m_memoryProperties = createInfo.m_physicalDevice.getMemoryProperties();
    instance->SetApiVersion(instance->m_cachedProperties.properties.apiVersion);

    QueueInitializeInfo queueInitializationInfo = instance->InitializeDeviceQueues(createInfo.m_requestedPipelines);
    instance->ProcessExtensionsRequest(createInfo.m_requestedExtensions);
    VulkanDeviceFeaturesAssembleData featuresAssembleData = instance->AssembleDeviceFeatures(createInfo.m_requestedFeatures);

    vk::DeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.queueCreateInfoCount = queueInitializationInfo.m_vulkanCreateInfo.size();
    deviceCreateInfo.pQueueCreateInfos = queueInitializationInfo.m_vulkanCreateInfo.data();
    std::vector<const char*> extensions = instance->QueryExtensionNames(VulkanExtensionQueryFilter::Supported | VulkanExtensionQueryFilter::Required);
    deviceCreateInfo.enabledExtensionCount = extensions.size();
    deviceCreateInfo.ppEnabledExtensionNames = extensions.data();
    deviceCreateInfo.pNext = &featuresAssembleData.m_featuresChain;

    vk::ResultValue<vk::raii::Device> deviceWrapper = instance->m_physicalDevice.createDevice(deviceCreateInfo);
    if(deviceWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return instance;
    }

    instance->m_features = featuresAssembleData.m_queryResult;
    instance->m_handle = std::move(deviceWrapper.value);
    instance->AssembleFormatsInfo();
    instance->InitializeWorkAllocatorPool();
    instance->InitializeBinarySemaphorePool();
    Photon::Result queueObtainResult = instance->ObtainQueues(std::move(queueInitializationInfo.m_queueFamilyRequestProperties),
        std::move(queueInitializationInfo.m_queueFamilyRequestInfo));
    instance->InitializeMemoryProvider(createInfo.m_memoryProviderType);
    instance->InitializeDeferredDeletionQueue();
    instance->InitializeCacheProviders();
    instance->InitializeBufferAllocators();
    instance->InitializeDescriptorAllocators();

    delete queueInitializationInfo.m_prioritiesAllocator;
    Photon::PushResult(queueObtainResult, inOutCreateParams);
    return instance;
}

vk::raii::Device & VulkanDevice::GetHandle() {
    return m_handle;
}

vk::Device VulkanDevice::GetRawHandle() const {
    return *m_handle;
}

const vk::raii::PhysicalDevice & VulkanDevice::GetPhysicalHandle() const {
    return m_physicalDevice;
}

const std::set<VulkanQueue *>& VulkanDevice::GetOperatingQueues() const {
    return m_operatingQueues;
}

bool VulkanDevice::TryGetQueue(VulkanRHLPipeline pipeline, VulkanQueue*& vulkanQueue) const {
    auto queueIterator = m_deviceQueues.find(pipeline);
    if (queueIterator == m_deviceQueues.end())
        return false;

    vulkanQueue = queueIterator->second;
    return true;
}

IVulkanDeviceMemoryProvider * VulkanDevice::GetMemoryProvider() const {
    return m_memoryProvider;
}

VulkanWorkAllocatorPool * VulkanDevice::GetWorkAllocatorPool() const {
    return m_workAllocatorPool;
}

vk::PhysicalDeviceProperties VulkanDevice::GetProperties() const {
    return m_cachedProperties.properties;
}

vk::PhysicalDeviceMemoryProperties VulkanDevice::GetMemoryProperties() const {
    return m_memoryProperties;
}

VulkanDeferredDeletionQueue* VulkanDevice::GetDeferredDeletionQueue() const {
    return m_deferredDeletionQueue;
}

VulkanPermanentBufferAllocator* VulkanDevice::GetPermanentBufferAllocator() const {
    return m_permanentBufferAllocator;
}

VulkanTemporaryBufferAllocator* VulkanDevice::GetTemporaryBufferAllocator() const {
    return m_temporaryBufferAllocator;
}

VulkanStagingBufferAllocator* VulkanDevice::GetStagingBufferAllocator() const {
    return m_stagingBufferAllocator;
}

VulkanTemporaryDescriptorSetAllocatorPool* VulkanDevice::GetTemporaryDescriptorSetAllocatorPool() const {
    return m_temporaryDescriptorSetAllocatorPool;
}

VulkanGraphicsPipeline* VulkanDevice::GetGFXPipeline(const VulkanRHLGraphicsPipelineDescriptor &desc) const {
    return m_gfxPipelineProvider->GetOrCreate(desc);
}

VulkanDescriptorSetLayout* VulkanDevice::GetDescriptorSetLayout(const VulkanDescriptorSetLayoutDescriptor &desc) const {
    return m_descriptorSetLayoutCache->GetOrCreate(desc);
}

VulkanPipelineLayout* VulkanDevice::GetPipelineLayout(const VulkanPipelineLayoutDescriptor &desc) const {
    return m_pipelineLayoutCache->GetOrCreate(desc);
}

void VulkanDevice::WaitIdle() const {
    vk::Result waitResult = m_handle.waitIdle();
}

const VulkanRHLFormatInfo& VulkanDevice::QueryBufferFormatInfo(VulkanRHLFormat rhlFormat) const {
    return m_formatsInfo[rhlFormat][VulkanFormatFeatureProviderType::bufferFeatures];
}

const VulkanRHLFormatInfo& VulkanDevice::QueryTextureFormatInfo(VulkanRHLFormat rhlFormat, VulkanRHLTextureUsage rhlUsage) const {
    return m_formatsInfo[rhlFormat][GetFormatProviderTypeFromTiling(Vulkan::DeduceImageTilingFromRHLUsage(rhlUsage))];
}

bool VulkanDevice::IsQueueFamilySuitable(VulkanRHLPipeline pipeline, vk::QueueFlags queueFamilyFlags) {
    bool supportsGraphics = static_cast<bool>(queueFamilyFlags & vk::QueueFlagBits::eGraphics);
    bool supportsCompute = static_cast<bool>(queueFamilyFlags & vk::QueueFlagBits::eCompute);
    bool supportsTransfer = static_cast<bool>(queueFamilyFlags & vk::QueueFlagBits::eTransfer);

    switch (pipeline) {
        case VulkanRHLPipeline::Graphics:
            return supportsGraphics && supportsCompute;
        case VulkanRHLPipeline::DedicatedCompute:
            return supportsCompute && !supportsGraphics;
        case VulkanRHLPipeline::DedicatedTransfer:
            return supportsTransfer && !supportsGraphics && !supportsCompute;
        default:
            return false;
    }
}

QueueInitializeInfo VulkanDevice::InitializeDeviceQueues(VulkanRHLPipeline requestedPipelines) {
    std::vector<vk::QueueFamilyProperties2> deviceQueueFamilies = m_physicalDevice.getQueueFamilyProperties2();
    std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;

    std::unordered_map<uint32_t, uint32_t> queueFamilyRequestProperties;
    std::unordered_map<VulkanRHLPipeline, uint32_t> queueFamilyRequestInfo;
    std::unordered_set<uint32_t> stagingQueueFamilies;
    std::vector<uint32_t> candidateQueueFamilies;
    queueFamilyRequestProperties.reserve(deviceQueueFamilies.size());
    candidateQueueFamilies.reserve(deviceQueueFamilies.size());
    queueFamilyRequestInfo.reserve(deviceQueueFamilies.size());

    uint32_t totalRequestedQueues = 0;

    using RawPipelineFlags = std::underlying_type_t<VulkanRHLPipeline>;
    RawPipelineFlags remainingPipelines = static_cast<RawPipelineFlags>(requestedPipelines);

    while(remainingPipelines) {
        RawPipelineFlags lowestRawPipelineFlag = remainingPipelines & (~remainingPipelines + 1);
        VulkanRHLPipeline inspectedPipeline = static_cast<VulkanRHLPipeline>(lowestRawPipelineFlag);
        remainingPipelines &= ~lowestRawPipelineFlag;

        for(size_t i = 0; i < deviceQueueFamilies.size(); i++) {
            if (IsQueueFamilySuitable(inspectedPipeline, deviceQueueFamilies[i].queueFamilyProperties.queueFlags)) {
                std::unordered_map<uint32_t, uint32_t>::iterator queueFamilyRequestIterator = queueFamilyRequestProperties.find(i);
                if (queueFamilyRequestIterator != queueFamilyRequestProperties.end())
                    candidateQueueFamilies.emplace_back(i);
                else {
                    queueFamilyRequestProperties.emplace(i, 1);
                    queueFamilyRequestInfo.emplace(inspectedPipeline, i);
                    ++totalRequestedQueues;
                    break;
                }
            }
        }

        if (!queueFamilyRequestInfo.contains(inspectedPipeline) && !candidateQueueFamilies.empty()) {
            ++queueFamilyRequestProperties[candidateQueueFamilies[0]];
            queueFamilyRequestInfo.emplace(inspectedPipeline, candidateQueueFamilies[0]);
            ++totalRequestedQueues;
        }

        candidateQueueFamilies.clear();
    }

    LinearAllocator* prioritiesAllocator = new LinearAllocator(LinearAllocatorCreateInfo::DedicateOnlyOversized(totalRequestedQueues * sizeof(float)));

    QueueInitializeInfo queueInitializeInfo;
    queueInitializeInfo.m_vulkanCreateInfo.reserve(queueFamilyRequestProperties.size());

    for (const std::pair<const uint32_t, uint32_t> &queueFamilyRequest: queueFamilyRequestProperties) {
        uint32_t queueCount = std::min(queueFamilyRequest.second, deviceQueueFamilies[queueFamilyRequest.first].queueFamilyProperties.queueCount);
        float* queuePriorityMemory = static_cast<float*>(*MemoryModule::AllocateMemory<LinearAllocator, float>(*prioritiesAllocator, queueCount).m_memory);
        std::fill_n(queuePriorityMemory, queueCount, 1.0f);
        vk::DeviceQueueCreateInfo queueInfo{{}, queueFamilyRequest.first, queueCount, queuePriorityMemory};
        queueInitializeInfo.m_vulkanCreateInfo.emplace_back(queueInfo);
        queueFamilyRequestProperties[queueFamilyRequest.first] = queueCount;
    }

    queueInitializeInfo.m_prioritiesAllocator = prioritiesAllocator;
    queueInitializeInfo.m_queueFamilyRequestProperties = std::move(queueFamilyRequestProperties);
    queueInitializeInfo.m_queueFamilyRequestInfo = std::move(queueFamilyRequestInfo);

    return queueInitializeInfo;
}

Photon::Result VulkanDevice::ObtainQueues(std::unordered_map<uint32_t, uint32_t> &&queueFamilyRequestProperties,
    std::unordered_map<VulkanRHLPipeline, uint32_t> &&queueFamilyRequestInfo) {
    std::vector<std::vector<VulkanQueue*>> createdQueues(m_physicalDevice.getQueueFamilyProperties2().size(), std::vector<VulkanQueue*>());
    m_deviceQueues.clear();

    for(std::pair<const VulkanRHLPipeline, uint32_t> &requestQueueInfo : queueFamilyRequestInfo) {
        if (createdQueues[requestQueueInfo.second].size() >= queueFamilyRequestProperties[requestQueueInfo.second])
            m_deviceQueues.emplace(requestQueueInfo.first, createdQueues[requestQueueInfo.second][0]);
        else {
            VulkanQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.m_vulkanDevice = this;
            queueCreateInfo.m_queueFamilyIndex = requestQueueInfo.second;
            queueCreateInfo.m_queueIndex = createdQueues[requestQueueInfo.second].size();
            InOutCreateParams<Photon::Result> inOutCreateParams{};
            VulkanQueue* queue = VulkanQueue::Create(queueCreateInfo, &inOutCreateParams);
            if (inOutCreateParams.m_result != Photon::Result::Success)
                return inOutCreateParams.m_result;

            m_deviceQueues.emplace(requestQueueInfo.first, queue);
            createdQueues[requestQueueInfo.second].emplace_back(queue);
        }
    }

    for (const std::pair<const VulkanRHLPipeline, VulkanQueue*>& queueData : m_deviceQueues) {
        m_operatingQueues.emplace(queueData.second);
    }

    return Photon::Result::Success;
}

VulkanDeviceFeaturesAssembleData VulkanDevice::AssembleDeviceFeatures(const std::vector<VulkanDeviceFeature> &requestedFeatures) {
    auto deviceFeaturesInfo = m_physicalDevice.getFeatures2<vk::PhysicalDeviceFeatures2,
                                                                            vk::PhysicalDeviceVulkan11Features,
                                                                            vk::PhysicalDeviceVulkan12Features,
                                                                            vk::PhysicalDeviceVulkan13Features,
                                                                            vk::PhysicalDeviceVulkan14Features>();

    uint32_t deviceApiVersion = m_physicalDevice.getProperties().apiVersion;
    VulkanDeviceFeaturesAssembleData featuresAssembleData;

    for (const VulkanDeviceFeature& feature : requestedFeatures) {
        VulkanFeatureNative vulkanFeature = ResolveFeature(feature.GetFeatureType(), deviceFeaturesInfo, deviceApiVersion, featuresAssembleData);
        bool isFeatureEnabled = vulkanFeature.m_isSupported || feature.IsRequired();
        vulkanFeature.m_featureEnabledRef = isFeatureEnabled;
        auto featureIterator = featuresAssembleData.m_queryResult.emplace(feature.GetFeatureType(), feature);
        featureIterator.first->second.MarkEnabled(isFeatureEnabled);
    }
    void** featureChainEnd = &featuresAssembleData.m_featuresChain.pNext;
    ADD_FEATURE_TO_CHAIN_SAFE(featureChainEnd, featuresAssembleData.m_features11, deviceApiVersion, vk::ApiVersion11)
    ADD_FEATURE_TO_CHAIN_SAFE(featureChainEnd, featuresAssembleData.m_features12, deviceApiVersion, vk::ApiVersion12)
    ADD_FEATURE_TO_CHAIN_SAFE(featureChainEnd, featuresAssembleData.m_features13, deviceApiVersion, vk::ApiVersion13)
    ADD_FEATURE_TO_CHAIN_SAFE(featureChainEnd, featuresAssembleData.m_features14, deviceApiVersion, vk::ApiVersion14)

    return featuresAssembleData;
}

VulkanFeatureNative VulkanDevice::ResolveFeature(VulkanDeviceFeatureType featureType,
    const vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features, vk::
    PhysicalDeviceVulkan12Features, vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceVulkan14Features> &
    deviceFeaturesInfo, uint32_t deviceApiVersion, VulkanDeviceFeaturesAssembleData &assembleData) {
    switch (featureType) {
        case VulkanDeviceFeatureType::ShaderDrawParameters:
            return VulkanFeatureNative(assembleData.m_features11.shaderDrawParameters,
                QUERY_FEATURE_SUPPORT_SAFE(vk::PhysicalDeviceVulkan11Features, shaderDrawParameters,
                    deviceFeaturesInfo, deviceApiVersion, vk::ApiVersion11));
        case VulkanDeviceFeatureType::DynamicRendering:
            return VulkanFeatureNative(assembleData.m_features13.dynamicRendering,
                QUERY_FEATURE_SUPPORT_SAFE(vk::PhysicalDeviceVulkan13Features, dynamicRendering,
                    deviceFeaturesInfo, deviceApiVersion, vk::ApiVersion13));
        case VulkanDeviceFeatureType::Synchronization2:
            return VulkanFeatureNative(assembleData.m_features13.synchronization2,
                QUERY_FEATURE_SUPPORT_SAFE(vk::PhysicalDeviceVulkan13Features, synchronization2,
                    deviceFeaturesInfo, deviceApiVersion, vk::ApiVersion13));
        case VulkanDeviceFeatureType::TimelineSemaphore:
            return VulkanFeatureNative(assembleData.m_features12.timelineSemaphore,
                QUERY_FEATURE_SUPPORT_SAFE(vk::PhysicalDeviceVulkan12Features, timelineSemaphore,
                    deviceFeaturesInfo, deviceApiVersion, vk::ApiVersion12));
        default:
            throw std::invalid_argument(StringFormatter("Unable to resolve feature of type ", static_cast<uint32_t>(featureType)));
    }
}

void VulkanDevice::InitializeMemoryProvider(VulkanMemoryProviderType memoryProviderType) {
    m_memoryProvider = Photon::Vulkan::DeviceMemoryProviderFactory::CreateVulkanDeviceMemoryProvider(memoryProviderType,
        this, Photon::Vulkan::AllocationConfiguration::g_defaultAllocationPreset,
        Photon::Vulkan::AllocationConfiguration::g_releaseEmptyMemoryPages);
}

void VulkanDevice::InitializeWorkAllocatorPool() {
    m_workAllocatorPool = VulkanWorkAllocatorPool::Create(VulkanWorkAllocatorPoolCreateInfo());
}

void VulkanDevice::InitializeBinarySemaphorePool() {
    VulkanBinarySemaphorePoolCreateInfo createInfo{};
    createInfo.m_vulkanDevice = this;
    InOutCreateParams<Photon::Result> inOut;
    m_binarySemaphorePool = VulkanBinarySemaphorePool::Create(createInfo, &inOut);
}

void VulkanDevice::InitializeDeferredDeletionQueue() {
    VulkanDeferredDeletionQueueCreateInfo createInfo{this};
    m_deferredDeletionQueue = VulkanDeferredDeletionQueue::Create(createInfo);
}

void VulkanDevice::InitializeBufferAllocators() {
    VulkanPermanentBufferAllocatorCreateInfo permanentCreateInfo{};
    permanentCreateInfo.m_vulkanDevice = this;
    permanentCreateInfo.m_pageSize = Photon::Vulkan::BufferPoolAllocationConfiguration::g_permanentBufferPageSize;

    m_permanentBufferAllocator = VulkanPermanentBufferAllocator::Create(permanentCreateInfo);

    VulkanTemporaryBufferAllocatorCreateInfo temporaryCreateInfo{};
    temporaryCreateInfo.m_vulkanDevice = this;
    temporaryCreateInfo.m_chunkSize = Photon::Vulkan::BufferPoolAllocationConfiguration::g_temporaryBufferChunkSize;
    temporaryCreateInfo.m_memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
    temporaryCreateInfo.m_usageFlags = Photon::Vulkan::RHLBufferUsageToVulkan(VulkanRHLBufferUsage::All);

    m_temporaryBufferAllocator = VulkanTemporaryBufferAllocator::Create(temporaryCreateInfo);

    VulkanStagingBufferAllocatorCreateInfo stagingCreateInfo{};
    stagingCreateInfo.m_vulkanDevice = this;
    m_stagingBufferAllocator = VulkanStagingBufferAllocator::Create(stagingCreateInfo);
}

void VulkanDevice::InitializeCacheProviders() {
    m_gfxPipelineProvider = VulkanGraphicsPipelineProvider::Create({this});
    m_descriptorSetLayoutCache = VulkanDescriptorSetLayoutCache::Create({this});
    m_pipelineLayoutCache = VulkanPipelineLayoutCache::Create({this});
}

void VulkanDevice::InitializeDescriptorAllocators() {
    m_temporaryDescriptorSetAllocatorPool = VulkanTemporaryDescriptorSetAllocatorPool::Create({this});
}

void VulkanDevice::QueryFormatInfo(VulkanRHLFormat rhlFormat) {
    const std::vector<vk::Format>& vulkanFormatsPriorityList = Vulkan::g_vulkanFormatMapPriorityList[rhlFormat];

    std::array<VulkanRHLFormatInfo, VulkanFormatFeatureProviderType::ProviderCount> vulkanFormatInfo{};
    for (vk::Format vulkanFormat : vulkanFormatsPriorityList) {
        vk::StructureChain<vk::FormatProperties2, vk::FormatProperties3> formatPropertiesChain =
            m_physicalDevice.getFormatProperties2<vk::FormatProperties2, vk::FormatProperties3>(vulkanFormat);

        vk::FormatProperties3 formatProperties = formatPropertiesChain.get<vk::FormatProperties3>();

        for (uint32_t i = 0 ; i < VULKAN_RHL_FORMAT_FEATURES_COUNT; i++) {
            VulkanRHLFormatFeatures formatFeature = static_cast<VulkanRHLFormatFeatures>(1u << i);
            vk::FormatFeatureFlagBits2 vulkanFormatFeature = Vulkan::RHLFormatFeatureToVulkan(formatFeature);

            APPEND_FORMAT_FEATURE_IF_SUPPORTED_AND_NOT_COMPLETED(formatProperties, optimalTilingFeatures, formatFeature, vulkanFormatFeature, vulkanFormatInfo)
            APPEND_FORMAT_FEATURE_IF_SUPPORTED_AND_NOT_COMPLETED(formatProperties, linearTilingFeatures, formatFeature, vulkanFormatFeature, vulkanFormatInfo)
            APPEND_FORMAT_FEATURE_IF_SUPPORTED_AND_NOT_COMPLETED(formatProperties, bufferFeatures, formatFeature, vulkanFormatFeature, vulkanFormatInfo)
        }

        for (uint32_t featureProvider = 0; featureProvider < VulkanFormatFeatureProviderType::ProviderCount; featureProvider++) {
            if (vulkanFormatInfo[featureProvider].m_supported)
                continue;

            const VulkanRHLStaticFormatInfo& staticFormatInfo = VulkanRHL::g_rhlStaticFormatInfo[rhlFormat];
            vulkanFormatInfo[featureProvider].m_staticInfo = &VulkanRHL::g_rhlStaticFormatInfo[rhlFormat];
            vulkanFormatInfo[featureProvider].m_nativeFormat = vulkanFormat;
            uint8_t vulkanBlockSize = vulkanFormat == vk::Format::eUndefined ? 0 : vk::blockSize(vulkanFormat);
            if (staticFormatInfo.m_blockSize != 0u)
                assert(staticFormatInfo.m_blockSize == vulkanBlockSize);

            vulkanFormatInfo[featureProvider].m_blockSize = vulkanBlockSize;

            if (HAS_ALL_FLAGS(vulkanFormatInfo[featureProvider].m_features, VulkanRHL::g_rhlStaticFormatInfo[rhlFormat].m_requiredFeatures))
                vulkanFormatInfo[featureProvider].m_supported = true;
            else
                vulkanFormatInfo[featureProvider].m_features = VulkanRHLFormatFeatures::None;
        }
    }

    m_formatsInfo[rhlFormat] = std::move(vulkanFormatInfo);
}

void VulkanDevice::AssembleFormatsInfo() {
    for (uint32_t format = 0; format < VulkanRHLFormat::F_Count; format++)
        QueryFormatInfo(static_cast<VulkanRHLFormat>(format));
}

VulkanDevice::VulkanFormatFeatureProviderType VulkanDevice::GetFormatProviderTypeFromTiling(VulkanResourceTilingType tiling) {
    switch (tiling) {
        case VulkanResourceTilingType::Optimal:
            return VulkanFormatFeatureProviderType::optimalTilingFeatures;
        case VulkanResourceTilingType::Linear:
            return VulkanFormatFeatureProviderType::linearTilingFeatures;
        default:
            throw std::runtime_error("");
    }
}
