#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include "RenderMesh.h"
#include "RenderMaterial.h"
#include "Resources/ShaderUniformStruct.h"
#include "CoreGlobals.h"
#include "RenderCommon.h"
#include "Pipelines/VulkanRHLPipelineDescriptor.h"

BEGIN_SHADER_UNIFORM_STRUCT(ObjectUniformData)
    SHADER_UNIFORM_MEMBER(glm::mat4, localToWorld)
END_SHADER_UNIFORM_STRUCT()

class VulkanRHLUniformBuffer;
class VulkanDynamicRHL;
class VulkanRHLCommandBuffer;

struct RenderTransform {
    glm::mat4 m_localToWorldMatrix;
};

struct RenderObjectCreateInfo {
    RenderMesh* m_mesh;
    RenderMaterial* m_material;
    RenderTransform m_transform;
};

struct RenderObjectInternalCreateInfo {
    RenderMesh* m_mesh;
    RenderMaterial* m_material;
    RenderTransform m_transform;
    VulkanDynamicRHL* m_dynamicRHL;
};

class RenderObject final : public RenderResource {
public:
    ~RenderObject() override;
    RenderObject() = default;
    RenderObject(const RenderObject& other) = delete;
    RenderObject(RenderObject&& other) noexcept;

    RenderObject& operator=(const RenderObject& other) = delete;
    RenderObject& operator=(RenderObject&& other) noexcept;

    [[nodiscard]] static Photon::Result Create(const RenderObjectInternalCreateInfo& createInfo, RenderObject& outObject);

    void UpdateTransform(const RenderTransform& transform);
    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer) override;

    [[nodiscard]] const VulkanRHLRasterDescriptor& GetPassRasterDescriptor(RenderGeometryPassType geometryPass) const {
        assert(geometryPass < m_passRasterDescriptors.size());
        return m_passRasterDescriptors[geometryPass];
    }

    [[nodiscard]] VulkanRHLUniformBuffer* GetObjectUniformDataBuffer() const {
        return m_objectUniformDataBuffer;
    }

    [[nodiscard]] RenderMesh* GetMesh() const {
        return m_mesh;
    }

    [[nodiscard]] RenderMaterial* GetMaterial() const {
        return m_material;
    }

private:
    RenderMesh* m_mesh = nullptr;
    RenderMaterial* m_material = nullptr;
    RenderTransform m_transform{};

    VulkanRHLUniformBuffer* m_objectUniformDataBuffer = nullptr;
    std::array<VulkanRHLRasterDescriptor, RenderGeometryPassType::GPT_Count> m_passRasterDescriptors;

    void GenerateRasterDescriptors();
};

class RenderScene;

class RenderObjectIdentifier {
public:
    explicit RenderObjectIdentifier(uint32_t* raw)
    : m_raw(raw) {}

    static RenderObjectIdentifier Invalid() {
        return RenderObjectIdentifier(nullptr);
    }

    [[nodiscard]] bool IsValid() const {
        return m_raw != nullptr;
    }

    [[nodiscard]] uint32_t GetRaw() const {
        return m_raw == nullptr ? UINT32_MAX : *m_raw;
    }

private:
    uint32_t* m_raw{};

    friend class RenderScene;
};
