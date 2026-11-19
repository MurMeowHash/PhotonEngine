#include "../../Public/Proxy/RenderMaterial.h"
#include "VulkanDynamicRHL.h"
#include "VulkanRHLCommandBuffer.h"
#include "RenderCoreCommon.h"

RenderMaterial::~RenderMaterial() {
    RenderMaterialFlusher::Get().UnmarkMaterialDirty(this);
    delete m_materialUniformBuffer;
    if (m_constantsSize != 0)
        std::free(m_constants);
}

void RenderMaterial::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    RenderResource::Commit(rhlCommandBuffer);
    rhlCommandBuffer->WriteUniformBuffer(m_materialUniformBuffer, m_constants, m_resourceTable);
}

RenderMaterial* RenderMaterial::CreateInternal(const RenderMaterialBasePassShaders& basePassShaders,
    const VulkanRHLUniformBufferLayout *bufferLayout, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    RHLUniformBufferExplicitCreateInfo bufferCreateInfo{VulkanRHLBufferUpdateFrequency::Dynamic, bufferLayout};
    InOutCreateParams<Photon::Result> bufferInOut{};
    VulkanRHLUniformBuffer* materialUniformBuffer = GET_DYNAMIC_RHL()->CreateRHLUniformBuffer(bufferCreateInfo, &bufferInOut);
    if (bufferInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(bufferInOut.m_result, inOutCreateParams);
        return nullptr;
    }

    RenderMaterial* instance = Photon::AllocateObject<RenderMaterial>(inOutCreateParams);
    instance->m_basePassShaders = basePassShaders;
    instance->m_materialLayout = bufferLayout;
    instance->m_materialUniformBuffer = materialUniformBuffer;
    const size_t constantsSize = bufferLayout->m_constantBufferSize * sizeof(std::byte);
    if (constantsSize != 0)
        instance->m_constants = static_cast<std::byte*>(std::malloc(constantsSize));
    instance->m_constantsSize = constantsSize;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void RenderMaterial::SetParametersInternal(const void* constants, const VulkanRHLUniformResourceTableWrite& resources) {
    if (constants != nullptr)
        memcpy(m_constants, constants, m_constantsSize);

    m_resourceTable = resources;
    RenderMaterialFlusher::Get().MarkMaterialDirty(this);
}

void RenderMaterialFlusher::MarkMaterialDirty(RenderMaterial *material) {
    if (material->IsDirty())
        return;

    m_dirtyMaterials.emplace_back(material);
    material->SetDirtyListPointer(m_dirtyMaterials.size() - 1);
}

void RenderMaterialFlusher::UnmarkMaterialDirty(RenderMaterial *material) {
    if (!material->IsDirty())
        return;

    const uint32_t dirtyListIndex = material->GetDirtyListPointer();
    std::swap(m_dirtyMaterials[dirtyListIndex], m_dirtyMaterials.back());
    m_dirtyMaterials[dirtyListIndex]->SetDirtyListPointer(dirtyListIndex);
    m_dirtyMaterials.pop_back();
}

void RenderMaterialFlusher::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    for (RenderMaterial* dirtyMaterial : m_dirtyMaterials)
        dirtyMaterial->Commit(rhlCommandBuffer);

    m_dirtyMaterials.clear();
}
