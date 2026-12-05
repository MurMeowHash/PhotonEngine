#include "../Public/ScreenPassRendering.h"

IMPLEMENT_GLOBAL_SHADER(ScreenPassVS, "Private/ScreenPass.hlsl", "ScreenPassVS", VulkanRHLShaderStage::Vertex)