#include "../../Public/Viewport/VulkanSwapChain.h"
#include "Device/VulkanDevice.h"
#include "Synchronization/VulkanBinarySemaphore.h"
#include "Viewport/VulkanSurface.h"
#include "VulkanUtils.h"
#include "Resources/VulkanResourceUtils.h"
#include "VulkanDefinitions.h"

VulkanSwapChain::~VulkanSwapChain() {
    m_vulkanDevice->WaitIdle();
    for (VulkanRHLTexture* image : m_images)
        delete image;

    (*m_vulkanDevice->GetHandle()).destroySwapchainKHR(m_handle);
}

VulkanSwapChain* VulkanSwapChain::Create(const VulkanSwapChainCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    if (createInfo.m_width == 0 || createInfo.m_height == 0) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    vk::ResultValue<vk::SurfaceCapabilitiesKHR> surfaceProperties =
        createInfo.m_vulkanDevice->GetPhysicalHandle().getSurfaceCapabilitiesKHR(*createInfo.m_vulkanSurface->GetHandle());

    if (surfaceProperties.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    vk::SwapchainCreateInfoKHR swapChainCreateInfo{};
    swapChainCreateInfo.surface = *createInfo.m_vulkanSurface->GetHandle();
    swapChainCreateInfo.minImageCount = GetSwapChainMinImageCount(surfaceProperties.value);

    vk::SurfaceFormatKHR surfaceFormat{};
    if (!TryGetSurfaceFormat(createInfo.m_vulkanDevice, createInfo.m_vulkanSurface, createInfo.m_format, surfaceFormat)) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    vk::ImageUsageFlags imageRequiredUsage = Vulkan::GetRequiredImageUsage();
    if ((surfaceProperties.value.supportedUsageFlags & imageRequiredUsage) != imageRequiredUsage) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    const uint32_t layersCount = 1u;

    swapChainCreateInfo.imageFormat = surfaceFormat.format;
    swapChainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
    swapChainCreateInfo.imageExtent = GetClampedExtents(createInfo.m_width, createInfo.m_height, surfaceProperties.value);
    swapChainCreateInfo.imageArrayLayers = layersCount;
    swapChainCreateInfo.imageUsage = imageRequiredUsage | vk::ImageUsageFlagBits::eColorAttachment;
    swapChainCreateInfo.imageSharingMode = vk::SharingMode::eExclusive;
    swapChainCreateInfo.preTransform = surfaceProperties->currentTransform;
    swapChainCreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
    swapChainCreateInfo.presentMode = GetPresentMode(createInfo.m_vulkanDevice, createInfo.m_vulkanSurface, createInfo.m_blockUntilVBlank);
    swapChainCreateInfo.clipped = vk::True;
    swapChainCreateInfo.oldSwapchain = createInfo.m_oldSwapChain == nullptr ? nullptr : createInfo.m_oldSwapChain->GetHandle();

    vk::ResultValue<vk::SwapchainKHR> swapChainWrapper =
        (*createInfo.m_vulkanDevice->GetHandle()).createSwapchainKHR(swapChainCreateInfo);

    if (swapChainWrapper.result != vk::Result::eSuccess) {
        Photon::PushResult(Photon::Result::UnknownFailure, inOutCreateParams);
        return nullptr;
    }

    VulkanQueue* presentQueue;
    Photon::Result presentQueueRetrieveResult = TryRetrievePresentQueue(createInfo.m_vulkanDevice, createInfo.m_vulkanSurface, presentQueue);
    if (presentQueueRetrieveResult != Photon::Result::Success) {
        Photon::PushResult(presentQueueRetrieveResult, inOutCreateParams);
        return nullptr;
    }

    VulkanSwapChain* instance = Photon::AllocateObject<VulkanSwapChain>(inOutCreateParams);
    instance->m_handle = swapChainWrapper.value;
    instance->m_format = createInfo.m_format;
    instance->m_vulkanDevice = createInfo.m_vulkanDevice;
    instance->m_presentQueue = presentQueue;
    Photon::Result imageRetrieveResult = instance->RetrieveImages(createInfo.m_width, createInfo.m_height, layersCount);
    Photon::PushResult(imageRetrieveResult, inOutCreateParams);
    return instance;
}

vk::SwapchainKHR VulkanSwapChain::GetHandle() const {
    return m_handle;
}

VulkanSwapChainState VulkanSwapChain::TryAcquireNextImageIndex(uint32_t& imageIndex, std::shared_ptr<VulkanBinarySemaphore>& acquireSemaphore) const {
    if (m_vulkanDevice->TryAllocateSemaphore(acquireSemaphore) != Photon::Result::Success)
        return VulkanSwapChainState::Unknown;

    VulkanSemaphoreLockResult acquireSemaphoreLock = acquireSemaphore->ScheduleAcquire();
    vk::ResultValue<uint32_t> acquiredImageWrapper = (*m_vulkanDevice->GetHandle()).acquireNextImageKHR(m_handle, UINT64_MAX, acquireSemaphoreLock.m_semaphoreHandle);
    VulkanSwapChainState swapChainState = ResolveSwapChainStateByVulkanResult(acquiredImageWrapper.result);
    if (!CanEverRender(swapChainState))
        return swapChainState;

    imageIndex = acquiredImageWrapper.value;
    return swapChainState;
}

VulkanRHLTexture* VulkanSwapChain::GetImageByIndex(uint32_t imageIndex) const {
    return m_images[imageIndex];
}

bool VulkanSwapChain::TryGetImageByIndex(uint32_t imageIndex, VulkanRHLTexture*& outImage) const {
    if (imageIndex >= m_images.size())
        return false;

    outImage = m_images[imageIndex];
    return true;
}

uint32_t VulkanSwapChain::GetImagesCount() const {
    return m_images.size();
}

VulkanRHLFormat VulkanSwapChain::GetFormat() const {
    return m_format;
}

VulkanSwapChainState VulkanSwapChain::Present(uint32_t imageIndex, const std::shared_ptr<VulkanBinarySemaphore>& renderFinishedSemaphore) const {
    VulkanSemaphoreLockResult semaphoreAcquire = renderFinishedSemaphore->ScheduleAcquire();
    vk::PresentInfoKHR presentInfo{};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &semaphoreAcquire.m_semaphoreHandle;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_handle;
    presentInfo.pImageIndices = &imageIndex;

    vk::Result presentResult = m_presentQueue->GetHandle().presentKHR(&presentInfo);
    return ResolveSwapChainStateByVulkanResult(presentResult);
}

Photon::Result VulkanSwapChain::RetrieveImages(uint32_t swapWidth, uint32_t swapHeight, uint32_t layersCount) {
    vk::ResultValue<std::vector<vk::Image>> imageRetrieveResult = m_vulkanDevice->GetRawHandle().getSwapchainImagesKHR(m_handle);
    if (imageRetrieveResult.result != vk::Result::eSuccess)
        return Photon::Result::UnknownFailure;

    m_images.reserve(imageRetrieveResult.value.size());
    VulkanExternalImageCreateInfo createInfo;
    createInfo.m_vulkanDevice = m_vulkanDevice;
    createInfo.m_format = m_format;
    createInfo.m_type = VulkanRHLTextureType::e2D;
    createInfo.m_usage = VulkanRHLTextureUsage::RenderTarget;
    createInfo.m_extent = glm::u32vec3(swapWidth, swapHeight, 1);
    createInfo.m_mipCount = 1;
    createInfo.m_layersCount = layersCount;
    createInfo.m_initialPipelineUsage = VulkanRHLPipelineUsage::RenderTarget;

    for (vk::Image rawImage: imageRetrieveResult.value) {
        createInfo.m_imageHandle = rawImage;
        m_images.emplace_back(VulkanRHLTexture::Create(createInfo));
    }

    return Photon::Result::Success;
}

uint32_t VulkanSwapChain::GetSwapChainMinImageCount(const vk::SurfaceCapabilitiesKHR &surfaceProperties) {
    uint32_t desiredImageCount = surfaceProperties.minImageCount + 1;
    return surfaceProperties.maxImageCount > 0
    ? std::clamp(desiredImageCount, surfaceProperties.minImageCount, surfaceProperties.maxImageCount)
    : desiredImageCount;
}

bool VulkanSwapChain::TryGetSurfaceFormat(VulkanDevice *vulkanDevice, VulkanSurface* vulkanSurface,
    VulkanRHLFormat requestedFormat, vk::SurfaceFormatKHR &surfaceFormat) {
    vk::ResultValue<std::vector<vk::SurfaceFormatKHR>> surfaceFormats =
        vulkanDevice->GetPhysicalHandle().getSurfaceFormatsKHR(*vulkanSurface->GetHandle());

    if (surfaceFormats.result != vk::Result::eSuccess)
        return false;

    const VulkanRHLFormatInfo& formatInfo = vulkanDevice->QueryTextureFormatInfo(requestedFormat, VulkanRHLTextureUsage::RenderTarget);
    if (!formatInfo.m_supported)
        return false;

    for (const vk::SurfaceFormatKHR& format: surfaceFormats.value) {
        if (format.format == formatInfo.m_nativeFormat && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
            surfaceFormat = format;
            return true;
        }
    }

    return false;
}

vk::Extent2D VulkanSwapChain::GetClampedExtents(uint32_t preferredWidth, uint32_t preferredHeight, const vk::SurfaceCapabilitiesKHR &surfaceProperties) {
    return vk::Extent2D(
        std::clamp(preferredWidth, surfaceProperties.minImageExtent.width, surfaceProperties.maxImageExtent.width),
        std::clamp(preferredHeight, surfaceProperties.minImageExtent.height, surfaceProperties.maxImageExtent.height)
        );
}

vk::PresentModeKHR VulkanSwapChain::GetPresentMode(VulkanDevice *vulkanDevice, VulkanSurface* vulkanSurface, bool blockUntilVBlank) {
    vk::ResultValue<std::vector<vk::PresentModeKHR>> availablePresentModes =
        vulkanDevice->GetPhysicalHandle().getSurfacePresentModesKHR(*vulkanSurface->GetHandle());

    if (availablePresentModes.result != vk::Result::eSuccess)
        return vk::PresentModeKHR::eFifo;

    if (!blockUntilVBlank) {
        for (vk::PresentModeKHR presentMode: availablePresentModes.value) {
            if (presentMode == vk::PresentModeKHR::eMailbox)
                return presentMode;
        }
    }

    return vk::PresentModeKHR::eFifo;
}

VulkanSwapChainState VulkanSwapChain::ResolveSwapChainStateByVulkanResult(vk::Result vkResult) {
    switch (vkResult) {
        case vk::Result::eSuccess:
            return VulkanSwapChainState::Healthy;
        case vk::Result::eErrorOutOfDateKHR:
            return VulkanSwapChainState::OutOtDate;
        case vk::Result::eSuboptimalKHR:
            return VulkanSwapChainState::Suboptimal;
        default:
            return VulkanSwapChainState::Unknown;
    }
}

Photon::Result VulkanSwapChain::TryRetrievePresentQueue(VulkanDevice *device, VulkanSurface* surface, VulkanQueue *&presentQueue) {
    // Graphics queue does not guarantee present support
    // Works for now but in the future present queue should be initialized in device and have separate context with commands
    VulkanQueue* gfxQueue;
    if (!device->TryGetQueue(VulkanRHLPipeline::Graphics, gfxQueue))
        return Photon::Result::UnknownFailure;

    vk::ResultValue<vk::Bool32> presentSupport = device->GetPhysicalHandle().getSurfaceSupportKHR(gfxQueue->GetQueueFamilyIndex(), *surface->GetHandle());
    if (presentSupport.result != vk::Result::eSuccess || !presentSupport.value)
        return Photon::Result::UnknownFailure;

    presentQueue = gfxQueue;
    return Photon::Result::Success;
}

bool VulkanSwapChain::CanEverRender(VulkanSwapChainState swapChainState) {
    return swapChainState == VulkanSwapChainState::Healthy || swapChainState == VulkanSwapChainState::Suboptimal;
}