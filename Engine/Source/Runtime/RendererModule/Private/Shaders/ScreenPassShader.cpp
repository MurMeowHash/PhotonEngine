#include "../../Public/Shaders/ScreenPassShader.h"

IMPLEMENT_GLOBAL_SHADER(ScreenPassVS, "Private/ScreenPass.hlsl", "ScreenPassVS", VulkanRHLShaderStage::Vertex);