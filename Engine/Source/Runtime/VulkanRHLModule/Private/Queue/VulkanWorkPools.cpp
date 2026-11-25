#include "../../Public/Queue/VulkanWorkPools.h"
#include "Allocator.h"

VulkanWorkAllocatorPool::VulkanWorkAllocatorPool()
: Pool(PoolLimits::Unlimited()) { }

void VulkanWorkAllocatorPool::ResetObject(LinearAllocator *object) {
    object->Reset();
}

VulkanWorkAllocatorPool* VulkanWorkAllocatorPool::Create([[maybe_unused]] const VulkanWorkAllocatorPoolCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanWorkAllocatorPool* instance = Photon::AllocateObject<VulkanWorkAllocatorPool>(inOutCreateParams);
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

LinearAllocator* VulkanWorkAllocatorPool::CreateObject(InOutCreateParams<Photon::Result> *inOutCreateParams) {
    LinearAllocator* allocator = Photon::AllocateObject<LinearAllocator>(inOutCreateParams,
        LinearAllocatorCreateInfo::WithChunkSize(sizeof(VulkanWorkBatch) * 8ull));
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return allocator;
}
