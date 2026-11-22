#include "../../Public/Proxy/RenderScene.h"
#include "RenderCoreCommon.h"

IMPLEMENT_GLOBAL_SHADER_UNIFORM_STRUCT(SceneUniformData, "Scene")

RenderScene::~RenderScene() {
    for (RenderObjectAllocData& allocData : m_objects)
        delete allocData.m_objectIndex;

    delete m_sceneUniformDataBuffer;
    delete m_renderEnvironment;
}

RenderScene* RenderScene::Create(MOCK_CREATE_INFO const RenderSceneCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanDynamicRHL* dynamicRHL = GET_DYNAMIC_RHL();

    RHLUniformBufferCreateInfo bufferCreateInfo{VulkanRHLBufferUpdateFrequency::Dynamic};
    InOutCreateParams<Photon::Result> bufferInOut{};
    VulkanRHLUniformBuffer* sceneUniformDataBuffer = dynamicRHL->CreateRHLUniformBuffer<SceneUniformData>(bufferCreateInfo, &bufferInOut);
    if (bufferInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(bufferInOut.m_result, inOutCreateParams);
        return nullptr;
    }

    RenderScene* instance = Photon::AllocateObject<RenderScene>(inOutCreateParams);
    instance->m_dynamicRHL = dynamicRHL;
    instance->m_sceneUniformDataBuffer = sceneUniformDataBuffer;
    instance->ResolveUniformMemberIndices();
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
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

RenderEnvironmentIdentifier RenderScene::CreateRenderEnvironment(const RenderEnvironmentCreateInfo &createInfo) {
    InOutCreateParams<Photon::Result> inOut{};
    m_renderEnvironment = RenderEnvironment::Create(createInfo, &inOut);
    MarkSceneBufferDirty();
    return RenderEnvironmentIdentifier(inOut.m_result);
}

void RenderScene::UpdateRenderEnvironmentSkyboxTexture(RenderEnvironmentIdentifier renderId, RenderTexture *skyboxTexture) {
    if (!renderId.IsValid())
        return;

    m_renderEnvironment->UpdateSkyboxTexture(skyboxTexture);
    MarkSceneBufferDirty();
}

void RenderScene::DestroyRenderEnvironment(RenderEnvironmentIdentifier renderId) {
    if (!renderId.IsValid())
        return;

    delete m_renderEnvironment;
    m_renderEnvironment = nullptr;
    MarkSceneBufferDirty();
}

void RenderScene::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    assert(m_renderEnvironment != nullptr); //TODO: use fallback render environment whenever one is not set

    for (uint32_t* dirtyObjectIndex : m_dirtyObjects)
        m_objects[*dirtyObjectIndex].m_object.Commit(rhlCommandBuffer);

    m_dirtyObjects.clear();
    RenderMaterialFlusher::Get().Commit(rhlCommandBuffer);

    if (m_isSceneBufferDirty) {
        VulkanRHLUniformResourceTableWrite sceneResourceWrite = VulkanRHLUniformResourceTableWrite::Create<SceneUniformData>();
        RenderTexture* skyboxTexture = m_renderEnvironment->GetSkyboxTexture();
        sceneResourceWrite.WriteTexture(m_skyboxTextureMemberIndex, skyboxTexture->GetRHLTexture());
        sceneResourceWrite.WriteSampler(m_skyboxTextureSamplerMemberIndex, skyboxTexture->GetRHLSampler());
        rhlCommandBuffer->WriteUniformBuffer(m_sceneUniformDataBuffer, nullptr, sceneResourceWrite);
        m_isSceneBufferDirty = false;
    }
}

void RenderScene::ResolveUniformMemberIndices() {
    m_skyboxTextureMemberIndex = m_sceneUniformDataBuffer->GetLayout()->FindResourceIndex("skyboxTexture");
    m_skyboxTextureSamplerMemberIndex = m_sceneUniformDataBuffer->GetLayout()->FindResourceIndex("skyboxTextureSampler");
}

void RenderScene::MarkObjectDirty(RenderObjectAllocData &renderObjectAllocData) {
    if (renderObjectAllocData.m_object.IsDirty())
        return;

    m_dirtyObjects.emplace_back(renderObjectAllocData.m_objectIndex);
    renderObjectAllocData.m_object.SetDirtyListPointer(m_dirtyObjects.size() - 1);
}

void RenderScene::MarkSceneBufferDirty() {
    m_isSceneBufferDirty = true;
}
