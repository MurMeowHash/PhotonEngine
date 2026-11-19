#pragma once

#include "ModuleBase.h"

class VulkanDynamicRHL;
class VulkanRHLCommandBufferImmediate;

class RenderCoreModule : public ModuleBase {
public:
    [[nodiscard]] Photon::Result StartUp() override;
    void Terminate() override;

private:
    VulkanDynamicRHL* m_dynamicRHL = nullptr;
    VulkanRHLCommandBufferImmediate* m_rhlCommandBufferImmediate = nullptr;
};
