#pragma once
#include "IRenderer.h"
#include "RendererGlobals.h"
#include <memory>

namespace Photon::RendererFactory {
    IRenderer* CreateRenderer(RendererType rendererType);
};