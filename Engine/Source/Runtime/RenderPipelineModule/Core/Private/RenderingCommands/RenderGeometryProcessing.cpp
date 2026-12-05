#include "../../Public/RenderingCommands/RenderGeometryProcessing.h"
#include "Proxy/RenderScene.h"
#include <cassert>
#include <algorithm>
#include "VulkanRHLCommandBuffer.h"

void RenderGeometryDrawCommandList::Begin(const RenderGeometryDrawCommandListBuildInfo &buildInfo) {
    m_geometryDrawCommands.clear();
    m_buildPassType = buildInfo.m_passType;
    m_buildSortFilter = buildInfo.m_sortFilter;
    m_buildRenderScene = buildInfo.m_renderScene;
}

void RenderGeometryDrawCommandList::AddDrawCommand(const RenderObject &sceneObject, uint32_t objectIndex) {
    m_geometryDrawCommands.emplace_back(GenerateSortKey(sceneObject, m_buildPassType, m_buildSortFilter), objectIndex);
}

void RenderGeometryDrawCommandList::End() {
    if (m_buildSortFilter != RenderGeometrySortFilter::None)
        std::ranges::sort(m_geometryDrawCommands, {}, &RenderGeometryDrawCommand::m_sortKey);
}

RenderGeometryPassType RenderGeometryDrawCommandList::GetBuildPassType() const {
    return m_buildPassType;
}

uint32_t RenderGeometryDrawCommandList::GetDrawCommandsCount() const {
    return m_geometryDrawCommands.size();
}

const RenderObject& RenderGeometryDrawCommandList::GetDrawCommandRenderObject(uint32_t commandIndex) const {
    assert(commandIndex < m_geometryDrawCommands.size());
    return m_buildRenderScene->GetRenderObject(m_geometryDrawCommands[commandIndex].m_renderObjectIndex);
}

uint64_t RenderGeometryDrawCommandList::GenerateSortKey(const RenderObject& sceneObject, RenderGeometryPassType passType,
                                                        RenderGeometrySortFilter sortFilter) {
    switch (sortFilter) {
        case RenderGeometrySortFilter::None:
            return 0ull;
        case RenderGeometrySortFilter::ByPipeline:
            return sceneObject.GetPassRasterDescriptor(passType).GetIdentifier();
        default:
            assert(false);
            return 0ull;
    }
}

void RenderCore::SubmitGeometryDrawCommandList(VulkanRHLCommandBuffer *rhlCommandBuffer, const RenderGeometryDrawCommandListSubmitInfo &submitInfo) {
    const RenderGeometryDrawCommandList* geometryList = submitInfo.m_geometryList;
    uint32_t geometryDrawCommandsCount = geometryList->GetDrawCommandsCount();

    for (uint32_t commandIndex = 0u; commandIndex < geometryDrawCommandsCount; commandIndex++) {
        const RenderObject& renderObject = geometryList->GetDrawCommandRenderObject(commandIndex);
        RenderMesh* objectMesh = renderObject.GetMesh();
        rhlCommandBuffer->BindPipeline(renderObject.GetPassRasterDescriptor(geometryList->GetBuildPassType()));
        rhlCommandBuffer->BindVertexInput(objectMesh->GetVertexInput());
        rhlCommandBuffer->SetPipelineUniformBuffer(renderObject.GetMaterial()->GetMaterialUniformDataBuffer());
        rhlCommandBuffer->SetPipelineUniformBuffer(renderObject.GetObjectUniformDataBuffer());
        rhlCommandBuffer->DrawMeshIndexed(objectMesh->GetIndexBuffer(), objectMesh->GetIndexCount());
    }
}
