#pragma once

#include "Proxy/RenderCommon.h"
#include <cstdint>
#include <vector>
#include <span>

class RenderScene;
class RenderObject;
enum VulkanRHLFormat : uint32_t;
class VulkanRHLCommandBuffer;

enum class RenderGeometrySortFilter : uint32_t {
    None = 0u,
    ByPipeline = 1u,
};

struct RenderGeometryDrawCommand {
    uint64_t m_sortKey;
    uint32_t m_renderObjectIndex;
};

struct RenderGeometryDrawCommandListBuildInfo {
    RenderScene* m_renderScene;
    RenderGeometrySortFilter m_sortFilter;
    RenderGeometryPassType m_passType;
};

class RenderGeometryDrawCommandList {
public:
    void Begin(const RenderGeometryDrawCommandListBuildInfo& buildInfo);
    void AddDrawCommand(const RenderObject& sceneObject, uint32_t objectIndex);
    void End();

    [[nodiscard]] RenderGeometryPassType GetBuildPassType() const;
    [[nodiscard]] uint32_t GetDrawCommandsCount() const;
    [[nodiscard]] const RenderObject& GetDrawCommandRenderObject(uint32_t commandIndex) const;

private:
    std::vector<RenderGeometryDrawCommand> m_geometryDrawCommands;
    RenderGeometryPassType m_buildPassType{};
    RenderGeometrySortFilter m_buildSortFilter{};
    RenderScene* m_buildRenderScene = nullptr;

    [[nodiscard]] static uint64_t GenerateSortKey(const RenderObject& sceneObject, RenderGeometryPassType passType,
        RenderGeometrySortFilter sortFilter);
};

struct RenderGeometryDrawCommandListSubmitInfo {
    const RenderGeometryDrawCommandList* m_geometryList;
};

namespace RenderCore {
    void SubmitGeometryDrawCommandList(VulkanRHLCommandBuffer* rhlCommandBuffer, const RenderGeometryDrawCommandListSubmitInfo& submitInfo);
}
