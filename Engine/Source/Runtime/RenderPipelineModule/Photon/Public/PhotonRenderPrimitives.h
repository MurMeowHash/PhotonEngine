#pragma once

#include "Proxy/RenderView.h"
#include "RenderingCommands/RenderGeometryProcessing.h"
#include <array>
#include "Proxy/RenderCommon.h"

struct PhotonRenderView : public RenderView {
    std::array<RenderGeometryDrawCommandList, RenderGeometryPassType::GPT_Count> m_geometryDrawLists;
};