#include "../../Public/Resources/VulkanRHLTexture.h"
#include "Device/VulkanDevice.h"
#include "Memory/VulkanMemoryCommon.h"
#include "VulkanUtils.h"
#include <numeric>
#include "VulkanRHLCommandWorkContext.h"
#include "Synchronization/VulkanPipelineBarrier.h"
#include "Resources/VulkanResourceUtils.h"

void VulkanRHLTexture::TrackUniformPipelineUsage(VulkanRHLPipelineUsage uniformPipelineUsage) {
    VulkanRHLViewableResource::TrackUniformPipelineUsage(uniformPipelineUsage);
    m_initialPipelineUsage = VulkanRHLPipelineUsage::None;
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
    instance->m_extent = createInfo.m_extent;
    instance->m_mipCount = createInfo.m_mipCount;
    instance->m_layersCount = createInfo.m_layersCount;
    instance->m_initialPipelineUsage = createInfo.m_initialPipelineUsage;
    instance->m_formatInfo = createInfo.m_vulkanDevice->QueryTextureFormatInfo(createInfo.m_format, createInfo.m_usage);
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
    if (createInfo.m_rhlInfo.m_type == VulkanRHLTextureType::T_Cube)
        vulkanCreateInfo.flags |= vk::ImageCreateFlagBits::eCubeCompatible;

    vulkanCreateInfo.imageType = Vulkan::RHLImageTypeToVulkan(createInfo.m_rhlInfo.m_type);
    vulkanCreateInfo.format = formatInfo.m_nativeFormat;
    vulkanCreateInfo.extent = Vulkan::ToVulkanExtent(createInfo.m_rhlInfo.m_extent);
    vulkanCreateInfo.mipLevels = createInfo.m_rhlInfo.m_mipCount;
    vulkanCreateInfo.arrayLayers = createInfo.m_rhlInfo.m_layersCount;
    vulkanCreateInfo.samples = vk::SampleCountFlagBits::e1;
    VulkanResourceTilingType tilingType = Vulkan::DeduceImageTilingFromRHLUsage(createInfo.m_rhlInfo.m_usage);
    vulkanCreateInfo.tiling = static_cast<vk::ImageTiling>(tilingType);
    vulkanCreateInfo.usage = Vulkan::GetRequiredImageUsage() | Vulkan::RHLImageUsageToVulkan(createInfo.m_rhlInfo.m_usage);
    vulkanCreateInfo.sharingMode = vk::SharingMode::eExclusive;
    vulkanCreateInfo.initialLayout = vk::ImageLayout::eUndefined;

    vk::ResultValue<vk::Image> imageWrapper = createInfo.m_vulkanDevice->GetRawHandle().createImage(vulkanCreateInfo);
    if (imageWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    if (!Vulkan::IsUsageValidForTextureOperations(createInfo.m_rhlInfo.m_initialPipelineUsage)) {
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
    instance->m_extent = createInfo.m_rhlInfo.m_extent;
    instance->m_formatInfo = createInfo.m_vulkanDevice->QueryTextureFormatInfo(createInfo.m_rhlInfo.m_format, createInfo.m_rhlInfo.m_usage);
    instance->m_initialPipelineUsage = createInfo.m_rhlInfo.m_initialPipelineUsage;
    instance->m_mipCount = createInfo.m_rhlInfo.m_mipCount;
    instance->m_layersCount = createInfo.m_rhlInfo.m_layersCount;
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

glm::u32vec3 VulkanRHLTexture::GetExtent() const {
    return m_extent;
}

VulkanRHLTextureWrite VulkanRHLTexture::BeginWrite(VulkanRHLCommandWorkContext* workContext, const VulkanRHLTextureWriteInfo &writeInfo) {
    assert(!m_pendingWrite.IsValid()
        && CheckMipWriteInBounds(writeInfo.m_baseMip, writeInfo.m_mipsCount)
        && CheckLayerWriteInBounds(writeInfo.m_baseLayer, writeInfo.m_layersCount));

    const uint64_t mipAlignment = GetMipAlignment();

    VulkanRHLTexturePendingWrite pendingWrite{};
    VulkanRHLTextureWrite writeResult{};
    writeResult.m_mipsCount = writeInfo.m_mipsCount;

    uint64_t writeSize{};
    for (uint32_t mipIndex = 0u; mipIndex < writeInfo.m_mipsCount; mipIndex++) {
        pendingWrite.m_pendingMipWriteData[mipIndex].m_mipOffset = Photon::MemoryOperationsCommon::AlignForward(writeSize, mipAlignment);
        const uint32_t mip = writeInfo.m_baseMip + mipIndex;
        const uint64_t mipWidth = VulkanRHL::GetMipDimensionSize(m_extent.x, mip);
        const uint64_t mipHeight = VulkanRHL::GetMipDimensionSize(m_extent.y, mip);
        const uint64_t mipDepth = VulkanRHL::GetMipDimensionSize(m_extent.z, mip);
        const uint64_t blockSize64 = static_cast<uint64_t>(m_formatInfo.m_blockSize);

        const uint64_t mipSize = mipWidth * mipHeight * mipDepth * blockSize64;
        const uint64_t mipWriteSize = mipSize * static_cast<uint64_t>(writeInfo.m_layersCount);

        pendingWrite.m_pendingMipWriteData[mipIndex].m_mipExtent = glm::u32vec3(mipWidth, mipHeight, mipDepth);

        VulkanRHLTextureWriteRange& mipWriteRange = writeResult.m_mipWriteResults[mipIndex];
        mipWriteRange.m_writeSize = mipWriteSize;
        mipWriteRange.m_blockStride = m_formatInfo.m_blockSize;
        mipWriteRange.m_rowStride = mipWidth * blockSize64;
        mipWriteRange.m_sliceStride = mipWidth * mipHeight * blockSize64;
        mipWriteRange.m_layerStride = mipSize;
        mipWriteRange.m_mipExtent = pendingWrite.m_pendingMipWriteData[mipIndex].m_mipExtent;

        writeSize = pendingWrite.m_pendingMipWriteData[mipIndex].m_mipOffset + mipWriteSize;
    }

    VulkanStagingBufferAllocation stagingBufferAllocation = m_vulkanDevice->GetStagingBufferAllocator()->AllocateBuffer(writeSize);
    if (!stagingBufferAllocation.IsValid())
        return VulkanRHLTextureWrite{};

    pendingWrite.m_stagingBufferAllocation = stagingBufferAllocation;
    uint8_t* stagingWriteDest = static_cast<uint8_t*>(stagingBufferAllocation.m_stagingBuffer->GetDataWriteDest());

    for (uint32_t mipIndex = 0u; mipIndex < writeInfo.m_mipsCount; mipIndex++)
        writeResult.m_mipWriteResults[mipIndex].m_writeDest = stagingWriteDest + pendingWrite.m_pendingMipWriteData[mipIndex].m_mipOffset;

    m_pendingWrite = pendingWrite;
    return writeResult;
}

void VulkanRHLTexture::EndWrite(VulkanRHLCommandWorkContext *workContext, const VulkanRHLTextureWriteInfo &writeInfo) {
    assert(m_pendingWrite.IsValid() && (IsInUniformPipelineUsage() || Vulkan::IsUsageValidForTextureOperations(m_initialPipelineUsage)));

    const vk::ImageAspectFlags textureAspect = m_defaultImageView->GetSubresourceRange().aspectMask;
    const vk::ImageSubresourceRange transferSubresourceRange = vk::ImageSubresourceRange(textureAspect, writeInfo.m_baseMip,
        writeInfo.m_mipsCount, writeInfo.m_baseLayer, writeInfo.m_layersCount);

    VulkanCommandBuffer* commandBuffer = workContext->GetCommandBuffer();

    VulkanPipelineBarrier transferTransitionBarrier{};
    transferTransitionBarrier.TransitionImage(this, m_uniformPipelineUsage, vk::ImageLayout::eTransferDstOptimal,
        &transferSubresourceRange, VulkanPipelineImageBarrierFlags::DiscardContent);
    commandBuffer->ExecutePipelineBarrier(std::move(transferTransitionBarrier));

    std::vector<vk::BufferImageCopy> copyRegions(writeInfo.m_mipsCount);
    for (uint32_t mipIndex = 0u; mipIndex < writeInfo.m_mipsCount; mipIndex++) {
        const uint32_t mip = writeInfo.m_baseMip + mipIndex;
        copyRegions[mipIndex].bufferOffset = m_pendingWrite.m_pendingMipWriteData[mipIndex].m_mipOffset;
        copyRegions[mipIndex].bufferRowLength = 0;
        copyRegions[mipIndex].bufferImageHeight = 0;
        copyRegions[mipIndex].imageSubresource = vk::ImageSubresourceLayers(textureAspect, mip, writeInfo.m_baseLayer,
            writeInfo.m_layersCount);
        copyRegions[mipIndex].imageOffset = vk::Offset3D(0, 0, 0);
        copyRegions[mipIndex].imageExtent = Vulkan::ToVulkanExtent(m_pendingWrite.m_pendingMipWriteData[mipIndex].m_mipExtent);
    }

    commandBuffer->GetHandle().copyBufferToImage(m_pendingWrite.m_stagingBufferAllocation.m_stagingBuffer->GetHandle(), m_handle,
        vk::ImageLayout::eTransferDstOptimal, copyRegions);

    if (Vulkan::IsUsageValidForTextureOperations(m_initialPipelineUsage))
        TrackUniformPipelineUsage(m_initialPipelineUsage);

    VulkanPipelineBarrier initialLayoutBarrier{};
    initialLayoutBarrier.TransitionImage(this, vk::ImageLayout::eTransferDstOptimal, m_uniformPipelineUsage, &transferSubresourceRange);
    commandBuffer->ExecutePipelineBarrier(std::move(initialLayoutBarrier));

    workContext->AddSyncEvent(VulkanWorkSyncEvent(
        StaticDelegate([vulkanDevice = m_vulkanDevice, stagingBufferAllocation = m_pendingWrite.m_stagingBufferAllocation]() mutable {
            vulkanDevice->GetStagingBufferAllocator()->FreeBuffer(stagingBufferAllocation);
        })));

    m_pendingWrite.Invalidate();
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
        m_mipCount,
        0,
        m_layersCount
        );

    m_defaultImageView = m_imageViewCache->GetOrCreate(VulkanImageViewDescriptor(
        GetDefaultImageViewType(),
        vulkanFormat,
        defaultComponentMapping,
        defaultSubresourceRange
        ));
}

vk::ImageViewType VulkanRHLTexture::GetDefaultImageViewType() const {
    switch (m_type) {
        case VulkanRHLTextureType::T_2D:
            return vk::ImageViewType::e2D;
        case VulkanRHLTextureType::T_Cube:
            return vk::ImageViewType::eCube;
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

bool VulkanRHLTexture::CheckMipWriteInBounds(uint32_t baseMip, uint32_t mipCount) const {
    return baseMip + mipCount <= m_mipCount;
}

bool VulkanRHLTexture::CheckLayerWriteInBounds(uint32_t baseLayer, uint32_t layersCount) const {
    return baseLayer + layersCount <= m_layersCount;
}
