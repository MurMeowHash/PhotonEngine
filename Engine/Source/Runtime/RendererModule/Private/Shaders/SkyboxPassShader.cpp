#include "../../Public/Shaders/SkyboxPassShader.h"

IMPLEMENT_GLOBAL_SHADER(SkyboxPassFS, "Private/SkyboxPass.hlsl", "SkyboxPassFS", VulkanRHLShaderStage::Fragment);