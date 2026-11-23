#pragma once
#include "VulkanBinarySemaphore.h"
#include "Pooling/Pools.h"

class VulkanDevice;

struct VulkanBinarySemaphorePoolCreateInfo {
    VulkanDevice* m_vulkanDevice;
};

class VulkanBinarySemaphorePool : public SafeBulkPool<VulkanBinarySemaphore> {
protected:
    VulkanBinarySemaphore* CreateObject(InOutCreateParams<Photon::Result> *inOutCreateParams) override;

public:
    VulkanBinarySemaphorePool();

    static VulkanBinarySemaphorePool* Create(const VulkanBinarySemaphorePoolCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

private:
    VulkanDevice* m_vulkanDevice = nullptr;
};
