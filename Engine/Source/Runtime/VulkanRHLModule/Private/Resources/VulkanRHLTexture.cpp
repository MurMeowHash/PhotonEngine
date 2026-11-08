#include "../../Public/Resources/VulkanRHLTexture.h"
#include "Device/VulkanDevice.h"
#include "Memory/VulkanMemoryCommon.h"

bool VulkanRHLTexture::IsDedicated() const {
    if (m_isExternal)
        return false;

    return m_activeAllocation.m_memory.IsDedicated();
}

void VulkanRHLTexture::CommitPendingTransitionScope() {
    CommitResourceTransitionScope(m_pendingTransitionScope);
    m_lastTransitionLayout = m_pendingTransitionScope.m_layout;
}

VulkanRHLTexture::~VulkanRHLTexture() {
    if (m_isExternal)
        delete m_imageViewCache;
    else {
        m_vulkanDevice->GetDeferredDeletionQueue()->Enqueue(VulkanDDQEntry(
        StaticDelegate([vulkanDevice = m_vulkanDevice, imageHandle = m_handle, activeAllocation = m_activeAllocation,
            imageViewCache = m_imageViewCache]() mutable {
            delete imageViewCache;

            vulkanDevice->GetRawHandle().destroyImage(imageHandle);
            vulkanDevice->GetMemoryProvider()->FreeMemory(activeAllocation);
        })));
    }
}

VulkanRHLTexture* VulkanRHLTexture::Create(const VulkanExternalImageCreateInfo& createInfo,
    InOutCreateParams<Photon::Result>* inOutCreateParams) {
    const VulkanRHLFormatInfo& formatInfo = createInfo.m_vulkanDevice->QueryTextureFormatInfo(createInfo.m_format, createInfo.m_usage);
    if (!formatInfo.m_supported) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanRHLTexture* instance = Photon::AllocateObject<VulkanRHLTexture, Photon::Result>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_handle = createInfo.m_imageHandle;
    instance->m_isExternal = true;
    instance->m_format = createInfo.m_format;
    instance->m_type = createInfo.m_type;
    instance->m_width = createInfo.m_width;
    instance->m_height = createInfo.m_height;
    instance->m_depth = createInfo.m_depth;
    instance->CreateImageViewCache();
    instance->PoolDefaultImageView(formatInfo.m_nativeFormat);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

VulkanRHLTexture* VulkanRHLTexture::Create(const VulkanRHLTextureCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    const VulkanRHLFormatInfo& formatInfo = createInfo.m_vulkanDevice->QueryTextureFormatInfo(createInfo.m_rhlInfo.m_format, createInfo.m_rhlInfo.m_usage);
    if (!formatInfo.m_supported) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    vk::ImageCreateInfo vulkanCreateInfo{};
    vulkanCreateInfo.imageType = Vulkan::RHLImageTypeToVulkan(createInfo.m_rhlInfo.m_type);
    vulkanCreateInfo.format = formatInfo.m_nativeFormat;
    vulkanCreateInfo.extent = vk::Extent3D(createInfo.m_rhlInfo.m_width, createInfo.m_rhlInfo.m_height, createInfo.m_rhlInfo.m_depth);
    vulkanCreateInfo.mipLevels = 1;
    vulkanCreateInfo.arrayLayers = 1;
    vulkanCreateInfo.samples = vk::SampleCountFlagBits::e1;
    VulkanResourceTilingType tilingType = Vulkan::DeduceImageTilingFromRHLUsage(createInfo.m_rhlInfo.m_usage);
    vulkanCreateInfo.tiling = static_cast<vk::ImageTiling>(tilingType);
    vulkanCreateInfo.usage = Vulkan::RHLImageUsageToVulkan(createInfo.m_rhlInfo.m_usage);
    vulkanCreateInfo.sharingMode = vk::SharingMode::eExclusive;
    vulkanCreateInfo.initialLayout = vk::ImageLayout::eUndefined;

    vk::ResultValue<vk::Image> imageWrapper = createInfo.m_vulkanDevice->GetRawHandle().createImage(vulkanCreateInfo);
    if (imageWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanRHLTexture* instance = Photon::AllocateObject<VulkanRHLTexture>(inOutCreateParams);
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_handle = imageWrapper.value;
    instance->m_isExternal = false;
    instance->m_format = createInfo.m_rhlInfo.m_format;
    instance->m_type = createInfo.m_rhlInfo.m_type;
    instance->m_tilingType = tilingType;
    instance->m_width = createInfo.m_rhlInfo.m_width;
    instance->m_height = createInfo.m_rhlInfo.m_height;
    instance->m_depth = createInfo.m_rhlInfo.m_depth;
    bool allocationResult = instance->AllocateImageMemory();

    if (!allocationResult) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return instance;
    }

    instance->CreateImageViewCache();
    instance->PoolDefaultImageView(formatInfo.m_nativeFormat);

    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

vk::Image VulkanRHLTexture::GetHandle() const {
    return m_handle;
}

VulkanImageView* VulkanRHLTexture::GetDefaultImageView() const {
    return m_defaultImageView;
}

VulkanRHLFormat VulkanRHLTexture::GetFormat() const {
    return m_format;
}

uint32_t VulkanRHLTexture::GetWidth() const {
    return m_width;
}

uint32_t VulkanRHLTexture::GetHeight() const {
    return m_height;
}

uint32_t VulkanRHLTexture::GetDepth() const {
    return m_depth;
}

void VulkanRHLTexture::TrackLastTransitionScope(const VulkanPipelineImageTransitionScope &transitionScope) {
    m_pendingTransitionScope = transitionScope;
}

vk::ImageLayout VulkanRHLTexture::GetLastLayout() const {
    return m_lastTransitionLayout;
}

void VulkanRHLTexture::CreateImageViewCache() {
    m_imageViewCache = new VulkanImageViewCache(m_vulkanDevice, this);
}

void VulkanRHLTexture::PoolDefaultImageView(vk::Format vulkanFormat) {
    vk::ComponentMapping defaultComponentMapping = vk::ComponentMapping(
        vk::ComponentSwizzle::eIdentity,
        vk::ComponentSwizzle::eIdentity,
        vk::ComponentSwizzle::eIdentity,
        vk::ComponentSwizzle::eIdentity
        );

    vk::ImageSubresourceRange defaultSubresourceRange = vk::ImageSubresourceRange(
        Vulkan::GetFullAspectFlagsFromFormat(vulkanFormat),
        0,
        1,
        0,
        1
        );

    m_defaultImageView = m_imageViewCache->PoolBlueprint(VulkanImageViewDescriptor(
        GetDefaultImageViewType(),
        vulkanFormat,
        defaultComponentMapping,
        defaultSubresourceRange
        ));
}

vk::ImageViewType VulkanRHLTexture::GetDefaultImageViewType() const {
    switch (m_type) {
        case VulkanRHLTextureType::e2D:
            return vk::ImageViewType::e2D;
        default:
            throw std::runtime_error("");
    }
}

bool VulkanRHLTexture::AllocateImageMemory() {
    m_activeAllocation = m_vulkanDevice->GetMemoryProvider()->AllocateImageMemory(m_handle, vk::MemoryPropertyFlagBits::eDeviceLocal,
        DedicatedMemoryRequirementsFlags::UseDedicatedIfPreferred, m_tilingType);

    if (!m_activeAllocation.IsValid())
        return false;

    vk::Result bindResult = Photon::VulkanMemoryCommon::BindImageMemory(m_vulkanDevice->GetRawHandle(), m_activeAllocation.m_memory, m_handle);
    return bindResult == vk::Result::eSuccess;
}
