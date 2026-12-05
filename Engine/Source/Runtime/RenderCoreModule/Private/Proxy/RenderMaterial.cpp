#include "../../Public/Proxy/RenderMaterial.h"
#include "VulkanDynamicRHL.h"
#include "VulkanRHLCommandBuffer.h"
#include "RenderCoreCommon.h"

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

RenderMaterial::~RenderMaterial() {
    RenderMaterialFlusher::Get().UnmarkMaterialDirty(this);
    delete m_materialUniformDataBuffer;
}

RenderMaterial* RenderMaterial::Create(const RenderMaterialCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams) {
    RHLUniformBufferExplicitCreateInfo bufferCreateInfo{VulkanRHLBufferUpdateFrequency::Dynamic, createInfo.m_materialLayout};
    InOutCreateParams<Photon::Result> bufferInOut{};
    VulkanRHLUniformBuffer* materialUniformBuffer = GET_DYNAMIC_RHL()->CreateRHLUniformBuffer(bufferCreateInfo, &bufferInOut);
    if (bufferInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(bufferInOut.m_result, inOutCreateParams);
        return nullptr;
    }

    RenderMaterial* instance = Photon::AllocateObject<RenderMaterial>(inOutCreateParams);
    instance->m_passShaders = createInfo.m_passShaders;
    instance->m_materialLayout = createInfo.m_materialLayout;
    instance->m_materialUniformDataBuffer = materialUniformBuffer;
    instance->m_constants.resize(createInfo.m_materialLayout->m_constantBufferSize);
    instance->m_resources.resize(createInfo.m_materialLayout->m_resourceIndices.size(), RenderMaterialResourceParameter::Invalid());
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void RenderMaterial::Commit(VulkanRHLCommandBuffer *rhlCommandBuffer) {
    RenderResource::Commit(rhlCommandBuffer);

    VulkanRHLUniformResourceTableWrite resourceWrite{m_materialLayout};
    for (uint32_t i = 0u; i < m_resources.size(); i++) {
        if (!m_resources[i].IsValid())
            continue;

        const uint32_t memberIndex = m_materialLayout->m_resourceIndices[i];
        switch (m_resources[i].m_resourceType) {
            case RenderMaterialResourceParameterType::Texture:
                {
                    RenderTexture* renderTexture = static_cast<RenderTexture*>(m_resources[i].m_shaderResource);
                    resourceWrite.WriteTexture(memberIndex, renderTexture->GetRHLTexture());
                    resourceWrite.WriteSampler(memberIndex + 1, renderTexture->GetRHLSampler());
                }
                break;
            default:
                throw std::runtime_error("");

        }
    }

    rhlCommandBuffer->WriteUniformBuffer(m_materialUniformDataBuffer, m_constants.data(), resourceWrite);
}