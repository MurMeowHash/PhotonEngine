#pragma once

#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Resources/ShaderUniformStruct.h"
#include "Resources/VulkanRHLBuffer.h"
#include <vector>
#include "RenderCommon.h"
#include "RenderShaderResource.h"
#include <array>

class VulkanRHLVertexShader;
class VulkanRHLFragmentShader;
class VulkanRHLUniformBuffer;
class VulkanDynamicRHL;
struct VulkanRHLUniformBufferLayout;
class VulkanRHLCommandBuffer;
class RenderMaterial;

enum class RenderMaterialResourceParameterType : uint32_t {
    None = 0u,
    Texture = 1u,
};

template<typename TResource>
concept ShaderResourcePointer = std::convertible_to<TResource, RenderShaderResource*>;

namespace RenderCore {
    template<ShaderResourcePointer TResource>
    [[nodiscard]] RenderMaterialResourceParameterType ResolveResourceParameterType() {
        if constexpr (std::is_convertible_v<TResource, RenderTexture*>)
            return RenderMaterialResourceParameterType::Texture;

        return RenderMaterialResourceParameterType::None;
    }
}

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

struct RenderMaterialPassShaders {
    VulkanRHLVertexShader* m_vertexShader;
    VulkanRHLFragmentShader* m_fragmentShader;
};

struct RenderMaterialCreateInfo {
    std::array<RenderMaterialPassShaders, RenderGeometryPassType::GPT_Count> m_passShaders;
    const VulkanRHLUniformBufferLayout* m_materialLayout;

    void AddPassShaders(RenderGeometryPassType geometryPassType, const RenderMaterialPassShaders& passShaders) {
        assert(geometryPassType < m_passShaders.size());
        m_passShaders[geometryPassType] = passShaders;
    }
};

struct RenderMaterialResourceParameter {
    RenderShaderResource* m_shaderResource;
    RenderMaterialResourceParameterType m_resourceType;

    static RenderMaterialResourceParameter Invalid() {
        return RenderMaterialResourceParameter(nullptr, RenderMaterialResourceParameterType::None);
    }

    [[nodiscard]] bool IsValid() const {
        return m_resourceType != RenderMaterialResourceParameterType::None;
    }
};

class RenderMaterial final : public RenderResource {
public:
    ~RenderMaterial() override;

    [[nodiscard]] static RenderMaterial* Create(const RenderMaterialCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] const VulkanRHLUniformBufferLayout* GetLayout() const {
        return m_materialLayout;
    }

    template<typename T>
    void SetParameter(uint32_t parameterIndex, T value) {
        assert(parameterIndex < m_materialLayout->m_members.size());

        if constexpr (std::is_convertible_v<T, RenderShaderResource*>) {
            m_resources[m_materialLayout->GetResourceIndexListIndex(parameterIndex)] =
                RenderMaterialResourceParameter(value, RenderCore::ResolveResourceParameterType<T>());
        }
        else {
            const VulkanRHLUniformBufferMember& member = m_materialLayout->m_members[parameterIndex];
            assert(member.m_type == VulkanRHL::DeduceUniformMemberType<T>());
            std::memcpy(m_constants.data() + member.m_offset, &value, sizeof(T));
        }

        RenderMaterialFlusher::Get().MarkMaterialDirty(this);
    }

    template<typename T>
    T GetParameter(uint32_t parameterIndex) const {
        assert(parameterIndex < m_materialLayout->m_members.size());

        if constexpr (std::is_convertible_v<T, RenderShaderResource*>) {
            return static_cast<T>(m_resources[m_materialLayout->GetResourceIndexListIndex(parameterIndex)].m_shaderResource);
        }

        const VulkanRHLUniformBufferMember& member = m_materialLayout->m_members[parameterIndex];
        assert(member.m_type == VulkanRHL::DeduceUniformMemberType<T>());
        T constant;
        std::memcpy(&constant, m_constants.data() + member.m_offset, sizeof(T));
        return constant;
    }

    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer) override;

    [[nodiscard]] const RenderMaterialPassShaders& GetPassShaders(RenderGeometryPassType geometryPassType) const {
        assert(geometryPassType < m_passShaders.size());
        return m_passShaders[geometryPassType];
    }

    [[nodiscard]] VulkanRHLUniformBuffer* GetMaterialUniformDataBuffer() const {
        return m_materialUniformDataBuffer;
    }

private:
    std::array<RenderMaterialPassShaders, RenderGeometryPassType::GPT_Count> m_passShaders{};

    const VulkanRHLUniformBufferLayout* m_materialLayout = nullptr;
    VulkanRHLUniformBuffer* m_materialUniformDataBuffer = nullptr;

    std::vector<std::byte> m_constants{};
    std::vector<RenderMaterialResourceParameter> m_resources{};
};
