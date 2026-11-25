#pragma once

#include <set>
#include "VulkanDeviceFeature.h"
#include "Entity/VulkanEntity.h"
#include "Memory/IVulkanDeviceMemoryProvider.h"
#include "Memory/VulkanMemoryProviderType.h"
#include "Pipelines/VulkanPipelineProvider.h"
#include "Queue/VulkanQueue.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Queue/VulkanWorkPools.h"
#include "Synchronization/VulkanSemaphorePool.h"
#include "Synchronization/VulkanTimelineSemaphore.h"
#include "Queue/VulkanDeferredDeletionQueue.h"
#include "Resources/VulkanBufferAllocator.h"
#include "Resources/VulkanStagingBufferAllocator.h"
#include "Descriptors/VulkanDescriptorSet.h"
#include "Descriptors/VulkanDescriptorSetAllocator.h"
#include "Pipelines/VulkanPipelineLayout.h"
#include "Resources/VulkanRHLFormat.h"
#include "Resources/VulkanRHLResourceDefinitions.h"
#include "VulkanDefinitions.h"

struct VulkanDeviceCreateInfo {
    vk::raii::PhysicalDevice m_physicalDevice = nullptr;
    VulkanRHLPipeline m_requestedPipelines = VulkanRHLPipeline::None;
    std::vector<VulkanExtension> m_requestedExtensions;
    std::vector<VulkanDeviceFeature> m_requestedFeatures;
    VulkanMemoryProviderType m_memoryProviderType;
};

struct VulkanDeviceFeaturesAssembleData {
    vk::PhysicalDeviceFeatures2 m_featuresChain;
    std::unordered_map<VulkanDeviceFeatureType, VulkanDeviceFeature> m_queryResult;

    vk::PhysicalDeviceVulkan11Features m_features11;
    vk::PhysicalDeviceVulkan12Features m_features12;
    vk::PhysicalDeviceVulkan13Features m_features13;
    vk::PhysicalDeviceVulkan14Features m_features14;
};

struct VulkanFeatureNative {
    vk::Bool32& m_featureEnabledRef;
    vk::Bool32 m_isSupported;
};

class LinearAllocator;

struct QueueInitializeInfo {
    std::vector<vk::DeviceQueueCreateInfo> m_vulkanCreateInfo;
    LinearAllocator* m_prioritiesAllocator;
    std::unordered_map<uint32_t, uint32_t> m_queueFamilyRequestProperties;
    std::unordered_map<VulkanRHLPipeline, uint32_t> m_queueFamilyRequestInfo;
};

class VulkanDevice : public VulkanEntity {
public:
    ~VulkanDevice() override;
    [[nodiscard]] bool TryGetAvailableExtensions(std::vector<vk::ExtensionProperties> &availableExtensions) const override;
public:
    [[nodiscard]] static VulkanDevice* Create(const VulkanDeviceCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] vk::raii::Device& GetHandle();
    [[nodiscard]] vk::Device GetRawHandle() const;
    [[nodiscard]] const vk::raii::PhysicalDevice& GetPhysicalHandle() const;
    [[nodiscard]] const std::set<VulkanQueue*>& GetOperatingQueues() const;
    [[nodiscard]] bool TryGetQueue(VulkanRHLPipeline pipeline, VulkanQueue*& vulkanQueue) const;
    [[nodiscard]] IVulkanDeviceMemoryProvider* GetMemoryProvider() const;
    [[nodiscard]] VulkanWorkAllocatorPool* GetWorkAllocatorPool() const;
    [[nodiscard]] vk::PhysicalDeviceProperties GetProperties() const;
    [[nodiscard]] vk::PhysicalDeviceMemoryProperties GetMemoryProperties() const;
    [[nodiscard]] VulkanDeferredDeletionQueue* GetDeferredDeletionQueue() const;
    [[nodiscard]] VulkanPermanentBufferAllocator* GetPermanentBufferAllocator() const;
    [[nodiscard]] VulkanTemporaryBufferAllocator* GetTemporaryBufferAllocator() const;
    [[nodiscard]] VulkanStagingBufferAllocator* GetStagingBufferAllocator() const;
    [[nodiscard]] VulkanTemporaryDescriptorSetAllocatorPool* GetTemporaryDescriptorSetAllocatorPool() const;

    template<std::derived_from<VulkanSemaphore> TSemaphore>
    [[nodiscard]] Photon::Result TryAllocateSemaphore(std::shared_ptr<TSemaphore>& outSema) {
        if constexpr (std::is_same_v<TSemaphore, VulkanBinarySemaphore>) {
            PoolAllocation<std::shared_ptr<VulkanBinarySemaphore>> semaphoreAllocation = m_binarySemaphorePool->PopSafeShared();
            if (!semaphoreAllocation.IsValid())
                return Photon::Result::UnknownFailure;

            outSema = std::move(semaphoreAllocation.m_object.m_handle);
            return Photon::Result::Success;
        }
        else if constexpr (std::is_same_v<TSemaphore, VulkanTimelineSemaphore>) {
            VulkanTimelineSemaphoreCreateInfo createInfo{};
            createInfo.m_vulkanDevice = this;
            createInfo.m_initialValue = 0;
            InOutCreateParams<Photon::Result> inOut{};
            outSema = std::make_shared<TSemaphore>(VulkanTimelineSemaphore::Create(createInfo, &inOut));
            return inOut.m_result;
        }
        else {
            return Photon::Result::UnknownFailure;
        }
    }

    template<std::derived_from<VulkanSemaphore> TSemaphore>
    void ReleaseSemaphore(std::shared_ptr<TSemaphore>& semaphore) const {
        semaphore.reset();
    }

    [[nodiscard]] VulkanGraphicsPipeline* GetGFXPipeline(const VulkanRHLGraphicsPipelineDescriptor& desc) const;
    [[nodiscard]] VulkanDescriptorSetLayout* GetDescriptorSetLayout(const VulkanDescriptorSetLayoutDescriptor& desc) const;
    [[nodiscard]] VulkanPipelineLayout* GetPipelineLayout(const VulkanPipelineLayoutDescriptor& desc) const;

    void WaitIdle() const;

    [[nodiscard]] const VulkanRHLFormatInfo& QueryBufferFormatInfo(VulkanRHLFormat rhlFormat) const;
    [[nodiscard]] const VulkanRHLFormatInfo& QueryTextureFormatInfo(VulkanRHLFormat rhlFormat, VulkanRHLTextureUsage rhlUsage) const;
private:
    enum VulkanFormatFeatureProviderType : uint32_t {
        optimalTilingFeatures = 0u,
        linearTilingFeatures = 1u,
        bufferFeatures = 2u,

        ProviderCount = 3u
    };

    vk::raii::PhysicalDevice m_physicalDevice = nullptr;
    vk::raii::Device m_handle = nullptr;

    std::unordered_map<VulkanRHLPipeline, VulkanQueue*> m_deviceQueues;
    std::unordered_map<VulkanDeviceFeatureType, VulkanDeviceFeature> m_features;

    IVulkanDeviceMemoryProvider* m_memoryProvider = nullptr;
    VulkanGraphicsPipelineProvider* m_gfxPipelineProvider = nullptr;
    VulkanWorkAllocatorPool* m_workAllocatorPool = nullptr;
    VulkanBinarySemaphorePool* m_binarySemaphorePool = nullptr;
    vk::PhysicalDeviceProperties2 m_cachedProperties{};
    vk::PhysicalDeviceMemoryProperties m_memoryProperties{};
    std::set<VulkanQueue*> m_operatingQueues{};
    VulkanDeferredDeletionQueue* m_deferredDeletionQueue = nullptr;
    VulkanPermanentBufferAllocator* m_permanentBufferAllocator = nullptr;
    VulkanTemporaryBufferAllocator* m_temporaryBufferAllocator = nullptr;
    VulkanStagingBufferAllocator* m_stagingBufferAllocator = nullptr;
    VulkanDescriptorSetLayoutCache* m_descriptorSetLayoutCache = nullptr;
    VulkanPipelineLayoutCache* m_pipelineLayoutCache = nullptr;
    VulkanTemporaryDescriptorSetAllocatorPool* m_temporaryDescriptorSetAllocatorPool = nullptr;

    std::array<std::array<VulkanRHLFormatInfo, VulkanFormatFeatureProviderType::ProviderCount>, VulkanRHLFormat::F_Count> m_formatsInfo{};

    [[nodiscard]] static bool IsQueueFamilySuitable(VulkanRHLPipeline pipeline, vk::QueueFlags queueFamilyFlags);
    QueueInitializeInfo InitializeDeviceQueues(VulkanRHLPipeline requestedPipelines);
    [[nodiscard]] Photon::Result ObtainQueues(std::unordered_map<uint32_t, uint32_t>&& queueFamilyRequestProperties,
        std::unordered_map<VulkanRHLPipeline, uint32_t>&& queueFamilyRequestInfo);

    [[nodiscard]] VulkanDeviceFeaturesAssembleData AssembleDeviceFeatures(const std::vector<VulkanDeviceFeature>& requestedFeatures);
    VulkanFeatureNative ResolveFeature(VulkanDeviceFeatureType featureType,
        const vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features,
                vk::PhysicalDeviceVulkan12Features, vk::PhysicalDeviceVulkan13Features,
                vk::PhysicalDeviceVulkan14Features>& deviceFeaturesInfo, uint32_t deviceApiVersion,
                VulkanDeviceFeaturesAssembleData& assembleData);
    void InitializeMemoryProvider(VulkanMemoryProviderType memoryProviderType);
    void InitializeWorkAllocatorPool();
    void InitializeBinarySemaphorePool();
    void InitializeDeferredDeletionQueue();
    void InitializeBufferAllocators();
    void InitializeCacheProviders();
    void InitializeDescriptorAllocators();

    void QueryFormatInfo(VulkanRHLFormat rhlFormat);
    void AssembleFormatsInfo();

    [[nodiscard]] static VulkanFormatFeatureProviderType GetFormatProviderTypeFromTiling(VulkanResourceTilingType tiling);
};