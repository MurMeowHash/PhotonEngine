#include "../Public/RenderPipelineCoreModule.h"
#include "RenderTargetPool.h"

Photon::Result RenderPipelineCoreModule::StartUp() {
    RenderPipeline::g_renderTargetPool = new RenderTargetPool();
    return Photon::Result::Success;
}

void RenderPipelineCoreModule::Terminate() {
    delete RenderPipeline::g_renderTargetPool;
}
