#include "../../Public/Shaders/UnlitShader.h"

IMPLEMENT_GLOBAL_SHADER(UnlitVS, "Private/Materials/Unlit.hlsl", "UnlitVS", VulkanRHLShaderStage::Vertex)
IMPLEMENT_GLOBAL_SHADER(UnlitFS, "Private/Materials/Unlit.hlsl", "UnlitFS", VulkanRHLShaderStage::Fragment)

IMPLEMENT_SHADER_UNIFORM_STRUCT(UnlitMaterial, "Material") // TODO: needs name overlapping for multiple material shaders to work in this context