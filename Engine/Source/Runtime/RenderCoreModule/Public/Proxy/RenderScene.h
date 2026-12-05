#pragma once

#include "RenderObject.h"
#include <vector>
#include "RenderEnvironment.h"
#include "Resources/ShaderUniformStruct.h"
#include "FactoryGlobals.h"
#include "CoreGlobals.h"

BEGIN_SHADER_UNIFORM_STRUCT(SceneUniformData)
    SHADER_UNIFORM_RESOURCE(VulkanRHLTexture*, skyboxTexture)
    SHADER_UNIFORM_RESOURCE(VulkanRHLSampler*, skyboxTextureSampler)
END_SHADER_UNIFORM_STRUCT()

class VulkanRHLCommandBuffer;
class VulkanDynamicRHL;
class VulkanRHLUniformBuffer;

struct RenderObjectAllocData {
    RenderObject m_object;
    uint32_t* m_objectIndex;
};

struct RenderSceneCreateInfo {

};

class RenderScene {
public:
    ~RenderScene();
    static RenderScene* Create(MOCK_CREATE_INFO const RenderSceneCreateInfo& createInfo, InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] RenderObjectIdentifier AddRenderObject(const RenderObjectCreateInfo& createInfo);
    void RemoveRenderObject(RenderObjectIdentifier renderObjectIdentifier);
    void UpdateRenderObjectTransform(RenderObjectIdentifier renderObjectIdentifier, const RenderTransform& transform);

    RenderEnvironmentIdentifier CreateRenderEnvironment(const RenderEnvironmentCreateInfo& createInfo);
    void UpdateRenderEnvironmentSkyboxTexture(RenderEnvironmentIdentifier renderId, RenderTexture* skyboxTexture);
    void DestroyRenderEnvironment(RenderEnvironmentIdentifier renderId);

    void Commit(VulkanRHLCommandBuffer* rhlCommandBuffer);

    [[nodiscard]] VulkanRHLUniformBuffer* GetSceneUniformDataBuffer() const {
        return m_sceneUniformDataBuffer;
    }

    [[nodiscard]] uint32_t GetObjectsCount() const {
        return m_objects.size();
    }

    [[nodiscard]] const RenderObject& GetRenderObject(uint32_t index) const {
        assert(index < m_objects.size());
        return m_objects[index].m_object;
    }

private:
    VulkanDynamicRHL* m_dynamicRHL = nullptr;
    VulkanRHLUniformBuffer* m_sceneUniformDataBuffer = nullptr;
    bool m_isSceneBufferDirty = false;
    uint32_t m_skyboxTextureMemberIndex{};
    uint32_t m_skyboxTextureSamplerMemberIndex{};

    std::vector<RenderObjectAllocData> m_objects{};
    std::vector<uint32_t*> m_dirtyObjects{};

    RenderEnvironment* m_renderEnvironment = nullptr;

    void ResolveUniformMemberIndices();

    void MarkObjectDirty(RenderObjectAllocData& renderObjectAllocData);
    void MarkSceneBufferDirty();
};
