#include "../Public/RenderCoreModule.h"
#include "RenderCoreCommon.h"
#include "Proxy/RenderMesh.h"

Photon::Result RenderCoreModule::StartUp() {
    m_dynamicRHL = GET_DYNAMIC_RHL();
    m_rhlCommandBufferImmediate = GET_COMMAND_BUFFER_IMMEDIATE();

    RenderMeshChannelDefaultVertexBufferCreateInfo createInfo{m_dynamicRHL, m_rhlCommandBufferImmediate};
    InOutCreateParams<Photon::Result> inOut{};
    RenderCore::g_renderMeshDefaultVertexBuffer = RenderMeshChannelDefaultVertexBuffer::Create(createInfo, &inOut);
    if (inOut.m_result != Photon::Result::Success)
        return inOut.m_result;

    return Photon::Result::Success;
}

void RenderCoreModule::Terminate() {
    delete RenderCore::g_renderMeshDefaultVertexBuffer;
}
