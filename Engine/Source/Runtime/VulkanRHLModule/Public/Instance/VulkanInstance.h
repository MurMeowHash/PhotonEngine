#pragma once

#define VULKAN_HPP_NO_EXCEPTIONS
#include <vulkan/vulkan_raii.hpp>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "VulkanDebugger.h"
#include "Entity/VulkanEntity.h"

enum class VulkanInstanceCreateFlags : uint32_t {
    None = 0u,
    AllowDropLayers = 1u << 1u,
    UseDebug = 1u << 2u,
    AllowDropDebug = 1u << 3u,
};

struct VulkanInstanceCreateInfo {
    std::vector<VulkanExtension> m_requestedExtensions;
    std::vector<const char*> m_requestedLayers;
    VulkanInstanceCreateFlags m_createFlags;
};

class VulkanInstance : public VulkanEntity {
public:
    ~VulkanInstance() override;
    [[nodiscard]] bool TryGetAvailableExtensions(std::vector<vk::ExtensionProperties> &availableExtensions) const override;
public:
    [[nodiscard]] static VulkanInstance* Create(const VulkanInstanceCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] const vk::raii::Instance& GetHandle() const;
private:
    vk::raii::Context m_vulkanContext;
    vk::raii::Instance m_handle = nullptr;
    VulkanDebugger* m_vulkanDebugger = nullptr;

    [[nodiscard]] std::vector<const char*> FilterValidationLayers(const std::vector<const char*>& requestedLayers, uint32_t& droppedLayersCount) const;
};