#pragma once

#include "Shaders/Shader.h"
#include "Resources/ShaderUniformStruct.h"
#include <glm/glm.hpp>

class UnlitVS : public Shader<VulkanRHLVertexShader> {
    DECLARE_GLOBAL_SHADER()
};

class UnlitFS : public Shader<VulkanRHLFragmentShader> {
    DECLARE_GLOBAL_SHADER()
};

BEGIN_SHADER_UNIFORM_STRUCT(UnlitMaterial)
    SHADER_UNIFORM_MEMBER(glm::vec4, baseColor)
    SHADER_UNIFORM_SAMPLED_TEXTURE(baseColorTexture)
END_SHADER_UNIFORM_STRUCT()
