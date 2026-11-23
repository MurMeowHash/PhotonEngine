#pragma once

#include "VulkanWorkContext.h"
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Pooling/Pools.h"

class VulkanQueue;
class LinearAllocator;

struct VulkanWorkAllocatorPoolCreateInfo {

};

class VulkanWorkAllocatorPool : public BulkPool<LinearAllocator> {
protected:
    LinearAllocator* CreateObject(InOutCreateParams<Photon::Result> *inOutCreateParams) override;
    void ResetObject(LinearAllocator *object) override;

public:
    VulkanWorkAllocatorPool();

    static VulkanWorkAllocatorPool* Create([[maybe_unused]] const VulkanWorkAllocatorPoolCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
};