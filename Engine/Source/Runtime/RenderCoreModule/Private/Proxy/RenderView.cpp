#include "../../Public/Proxy/RenderView.h"
#include "RenderCoreCommon.h"

IMPLEMENT_GLOBAL_SHADER_UNIFORM_STRUCT(ViewUniformData, "View")

RenderViewState::~RenderViewState() {
    delete m_viewUniformDataBuffer;
}

RenderViewState* RenderViewState::Create(const RenderViewStateCreateInfo &createInfo, InOutCreateParams<Photon::Result> *inOutCreateParams) {
    VulkanDynamicRHL* dynamicRHL = GET_DYNAMIC_RHL();
    RHLUniformBufferCreateInfo bufferCreateInfo{VulkanRHLBufferUpdateFrequency::Volatile};
    InOutCreateParams<Photon::Result> bufferInOut{};
    VulkanRHLUniformBuffer* viewUniformDataBuffer = dynamicRHL->CreateRHLUniformBuffer<ViewUniformData>(bufferCreateInfo, &bufferInOut);

    if (bufferInOut.m_result != Photon::Result::Success) {
        Photon::PushResult(bufferInOut.m_result, inOutCreateParams);
        return nullptr;
    }

    RenderViewState* instance = Photon::AllocateObject<RenderViewState>(inOutCreateParams);
    instance->m_viewUniformDataBuffer = viewUniformDataBuffer;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}
