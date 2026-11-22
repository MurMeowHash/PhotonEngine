#include "../../Public/Proxy/RenderEnvironment.h"

RenderEnvironment* RenderEnvironment::Create(const RenderEnvironmentCreateInfo &createInfo,
    InOutCreateParams<Photon::Result> *inOutCreateParams) {
    RenderEnvironment* instance = Photon::AllocateObject<RenderEnvironment>(inOutCreateParams);
    instance->m_skyboxTexture = createInfo.m_skyboxTexture;
    Photon::PushResult(Photon::Result::Success, inOutCreateParams);
    return instance;
}

void RenderEnvironment::UpdateSkyboxTexture(RenderTexture *skyboxTexture) {
    m_skyboxTexture = skyboxTexture;
}
