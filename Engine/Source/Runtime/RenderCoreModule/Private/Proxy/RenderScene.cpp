#include "../../Public/Proxy/RenderScene.h"
#include "RenderCoreCommon.h"

RenderScene::~RenderScene() {
    for (RenderObjectAllocData& allocData : m_objects)
        delete allocData.m_objectIndex;
}

RenderScene::RenderScene() {
    m_dynamicRHL = GET_DYNAMIC_RHL();
}

RenderObjectIdentifier RenderScene::AddRenderObject(const RenderObjectCreateInfo &createInfo) {
    RenderObjectInternalCreateInfo internalCreateInfo{createInfo.m_mesh, createInfo.m_material, createInfo.m_transform, m_dynamicRHL};
    RenderObject renderObject;
    Photon::Result objectCreateResult = RenderObject::Create(internalCreateInfo, renderObject);
    if (objectCreateResult != Photon::Result::Success)
        return RenderObjectIdentifier::Invalid();

    uint32_t* objectIndex = new uint32_t(m_objects.size());
    m_objects.emplace_back(std::move(renderObject), objectIndex);
    MarkObjectDirty(m_objects.back());
    return RenderObjectIdentifier(objectIndex);
}

void RenderScene::RemoveRenderObject(RenderObjectIdentifier renderObjectIdentifier) {
    if (!renderObjectIdentifier.IsValid())
        return;

    uint32_t renderObjectIndex = renderObjectIdentifier.GetRaw();
    RenderObjectAllocData& removedObjectAllocData = m_objects[renderObjectIndex];
    if (removedObjectAllocData.m_object.IsDirty()) {
        const uint32_t removedObjectDirtyListPointer = removedObjectAllocData.m_object.GetDirtyListPointer();
        std::swap(m_dirtyObjects[removedObjectDirtyListPointer], m_dirtyObjects.back());
        m_objects[*m_dirtyObjects[removedObjectDirtyListPointer]].m_object.SetDirtyListPointer(removedObjectDirtyListPointer);
        m_dirtyObjects.pop_back();
    }

    std::swap(removedObjectAllocData, m_objects.back());
    *m_objects[renderObjectIndex].m_objectIndex = renderObjectIndex;
    m_objects.pop_back();
    delete renderObjectIdentifier.m_raw;
}

void RenderScene::UpdateRenderObjectTransform(RenderObjectIdentifier renderObjectIdentifier, const RenderTransform& transform) {
    if (!renderObjectIdentifier.IsValid())
        return;

    RenderObjectAllocData& renderObjectAllocData = m_objects[renderObjectIdentifier.GetRaw()];
    renderObjectAllocData.m_object.UpdateTransform(transform);
    MarkObjectDirty(renderObjectAllocData);
}

void RenderScene::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    for (uint32_t* dirtyObjectIndex : m_dirtyObjects)
        m_objects[*dirtyObjectIndex].m_object.Commit(rhlCommandBuffer);

    m_dirtyObjects.clear();

    RenderMaterialFlusher::Get().Commit(rhlCommandBuffer);
}

void RenderScene::MarkObjectDirty(RenderObjectAllocData &renderObjectAllocData) {
    if (renderObjectAllocData.m_object.IsDirty())
        return;

    m_dirtyObjects.emplace_back(renderObjectAllocData.m_objectIndex);
    renderObjectAllocData.m_object.SetDirtyListPointer(m_dirtyObjects.size() - 1);
}
