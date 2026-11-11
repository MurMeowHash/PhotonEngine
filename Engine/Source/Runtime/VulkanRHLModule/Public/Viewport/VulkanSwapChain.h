#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Resources/VulkanRHLTexture.h"

class VulkanDevice;
class VulkanSurface;
class VulkanSwapChain;
class VulkanBinarySemaphore;
class VulkanQueue;

struct VulkanSwapChainCreateInfo {
    VulkanDevice* m_vulkanDevice;
    VulkanSurface* m_vulkanSurface;
    uint32_t m_width;
    uint32_t m_height;
    VulkanRHLFormat m_format;
    bool m_blockUntilVBlank;
    VulkanSwapChain* m_oldSwapChain;
};

enum class VulkanSwapChainState {
    Unknown = 0,
    Healthy = 1,
    OutOtDate = 2,
    Suboptimal = 3,
};

class VulkanSwapChain {
public:
    ~VulkanSwapChain();
    [[nodiscard]] static VulkanSwapChain* Create(const VulkanSwapChainCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] static bool CanEverRender(VulkanSwapChainState swapChainState);
    [[nodiscard]] vk::SwapchainKHR GetHandle() const;
    [[nodiscard]] VulkanSwapChainState TryAcquireNextImageIndex(uint32_t& imageIndex, std::shared_ptr<VulkanBinarySemaphore>& acquireSemaphore) const;
    [[nodiscard]] VulkanRHLTexture* GetImageByIndex(uint32_t imageIndex) const;
    [[nodiscard]] bool TryGetImageByIndex(uint32_t imageIndex, VulkanRHLTexture*& outImage) const;
    [[nodiscard]] uint32_t GetImagesCount() const;
    [[nodiscard]] VulkanRHLFormat GetFormat() const;
    [[nodiscard]] VulkanSwapChainState Present(uint32_t imageIndex, const std::shared_ptr<VulkanBinarySemaphore>& renderFinishedSemaphore) const;
private:
    vk::SwapchainKHR m_handle = nullptr;
    std::vector<VulkanRHLTexture*> m_images;
    VulkanRHLFormat m_format{};

    VulkanDevice* m_vulkanDevice = nullptr;
    VulkanQueue* m_presentQueue = nullptr;

    [[nodiscard]] Photon::Result RetrieveImages(uint32_t swapWidth, uint32_t swapHeight, uint32_t layersCount);

    [[nodiscard]] static uint32_t GetSwapChainMinImageCount(const vk::SurfaceCapabilitiesKHR& surfaceProperties);
    [[nodiscard]] static bool TryGetSurfaceFormat(VulkanDevice* vulkanDevice, VulkanSurface* vulkanSurface, VulkanRHLFormat requestedFormat,
        vk::SurfaceFormatKHR& surfaceFormat);
    [[nodiscard]] static vk::Extent2D GetClampedExtents(uint32_t preferredWidth, uint32_t preferredHeight, const vk::SurfaceCapabilitiesKHR& surfaceProperties);
    [[nodiscard]] static vk::PresentModeKHR GetPresentMode(VulkanDevice* vulkanDevice, VulkanSurface* vulkanSurface, bool vSyncEnabled);
    [[nodiscard]] static VulkanSwapChainState ResolveSwapChainStateByVulkanResult(vk::Result vkResult);
    [[nodiscard]] static Photon::Result TryRetrievePresentQueue(VulkanDevice* device, VulkanSurface* surface, VulkanQueue*& presentQueue);
};