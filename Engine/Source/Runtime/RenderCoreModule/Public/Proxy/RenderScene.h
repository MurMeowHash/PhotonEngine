#pragma once

#include "RenderObject.h"
#include <vector>

class VulkanRHLCommandBuffer;
class VulkanDynamicRHL;

struct RenderObjectAllocData {
    RenderObject m_object;
    uint32_t* m_objectIndex;
};

class RenderScene {
public:
    ~RenderScene();
    RenderScene();
    [[nodiscard]] RenderObjectIdentifier AddRenderObject(const RenderObjectCreateInfo& createInfo);
    void RemoveRenderObject(RenderObjectIdentifier renderObjectIdentifier);
    void UpdateRenderObjectTransform(RenderObjectIdentifier renderObjectIdentifier, const RenderTransform& transform);
    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer);
private:
    VulkanDynamicRHL* m_dynamicRHL = nullptr;

    std::vector<RenderObjectAllocData> m_objects{};
    std::vector<uint32_t*> m_dirtyObjects{};

    void MarkObjectDirty(RenderObjectAllocData& renderObjectAllocData);
};
