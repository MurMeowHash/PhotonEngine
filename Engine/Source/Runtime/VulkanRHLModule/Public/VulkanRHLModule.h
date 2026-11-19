#pragma once

#include "IVulkanRHLFactory.h"
#include "ModuleBase.h"
#include "VulkanDynamicRHL.h"
#include "Shaders/VulkanRHLShaderCompiler.h"
#include "VulkanRHLCommandBufferImmediate.h"

class GlobalShadersBlob;

class VulkanRHLModule : public ModuleBase {
public:
    [[nodiscard]] Photon::Result StartUp() override;
    void Terminate() override;

    [[nodiscard]] VulkanDynamicRHL* GetVulkanDynamicRHL() const;
    [[nodiscard]] GlobalShadersBlob* GetGlobalShadersBlob() const;
    [[nodiscard]] VulkanRHLCommandBufferImmediate* GetCommandBufferImmediate() const;
private:
    IVulkanRHLFactory* m_vulkanRHLFactory = nullptr;
    VulkanDynamicRHL* m_vulkanDynamicRHL = nullptr;
    VulkanRHLCommandBufferImmediate* m_vulkanRHLCommandBufferImmediate = nullptr;
    VulkanRHLShaderCompiler* m_vulkanRHLShaderCompiler = nullptr;
    GlobalShadersBlob* m_globalShadersBlob = nullptr;

    [[nodiscard]] Photon::Result CreateShaderCompiler();
    [[nodiscard]] Photon::Result CreateGlobalShaderBlob();
};
