#pragma once

#include "ModuleBase.h"

class RenderPipelineCoreModule : public ModuleBase {
public:
    [[nodiscard]] Photon::Result StartUp() override;
    void Terminate() override;
};
