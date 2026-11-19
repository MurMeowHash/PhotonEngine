#pragma once

#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Resources/ShaderUniformStruct.h"
#include "Resources/VulkanRHLBuffer.h"
#include <vector>
#include "RenderCommon.h"

class VulkanRHLVertexShader;
class VulkanRHLFragmentShader;
class VulkanRHLUniformBuffer;
class VulkanDynamicRHL;
struct VulkanRHLUniformBufferLayout;
class VulkanRHLCommandBuffer;

struct RenderMaterialBasePassShaders {
    VulkanRHLVertexShader* m_vertexShader;
    VulkanRHLFragmentShader* m_fragmentShader;
};

template<LayoutableUniformStruct TUniformStruct>
struct RenderMaterialParameters {
    const TUniformStruct* m_constants;
    VulkanRHLUniformResourceTableTypedWrite<TUniformStruct> m_resourceTable;
};

template<LayoutableUniformStruct TUniformStruct>
struct RenderMaterialCreateInfo {
    RenderMaterialBasePassShaders m_basePassShaders;
    const RenderMaterialParameters<TUniformStruct>* m_parameters;
};

class RenderMaterial final : public RenderResource {
public:
    ~RenderMaterial() override;

    template<LayoutableUniformStruct TUniformStruct>
    static RenderMaterial* Create(const RenderMaterialCreateInfo<TUniformStruct>& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) {
        RenderMaterial* instance = CreateInternal(createInfo.m_basePassShaders, TUniformStruct::GetBufferLayout(), inOutCreateParams);
        instance->SetParameters(*createInfo.m_parameters);
        return instance;
    }

    template<LayoutableUniformStruct TUniformStruct>
    void SetParameters(const RenderMaterialParameters<TUniformStruct>& parameters) {
        assert(TUniformStruct::GetBufferLayout() == m_materialLayout);
        SetParametersInternal(parameters.m_constants, parameters.m_resourceTable);
    }

    template<LayoutableUniformStruct TUniformStruct>
    RenderMaterialParameters<TUniformStruct> GetParameters() const {
        assert(TUniformStruct::GetBufferLayout() == m_materialLayout);
        return RenderMaterialParameters<TUniformStruct>(reinterpret_cast<const TUniformStruct*>(m_constants),
            VulkanRHLUniformResourceTableTypedWrite<TUniformStruct>(m_resourceTable));
    }

    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer) override;

private:
    RenderMaterialBasePassShaders m_basePassShaders{};

    const VulkanRHLUniformBufferLayout* m_materialLayout = nullptr;
    VulkanRHLUniformBuffer* m_materialUniformBuffer = nullptr;

    std::byte* m_constants = nullptr;
    size_t m_constantsSize{};
    VulkanRHLUniformResourceTableWrite m_resourceTable{};

    static RenderMaterial* CreateInternal(const RenderMaterialBasePassShaders& basePassShaders,
        const VulkanRHLUniformBufferLayout* materialLayout, InOutCreateParams<Photon::Result>* inOutCreateParams);

    void SetParametersInternal(const void* constants, const VulkanRHLUniformResourceTableWrite& resources);
};

class RenderMaterialFlusher {
public:
    static RenderMaterialFlusher& Get() {
        static RenderMaterialFlusher flusher{};
        return flusher;
    }

    void MarkMaterialDirty(RenderMaterial* material);
    void UnmarkMaterialDirty(RenderMaterial* material);
    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer);
private:
    std::vector<RenderMaterial*> m_dirtyMaterials;
};
