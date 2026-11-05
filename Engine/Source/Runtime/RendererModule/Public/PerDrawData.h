#pragma once

#include <glm/glm.hpp>
#include "Resources/ShaderUniformStruct.h"
#include "Resources/VulkanRHLResourceDefinitions.h"

BEGIN_SHADER_UNIFORM_STRUCT(PerDrawData)
    SHADER_UNIFORM_MEMBER(glm::vec3, Tint)
END_SHADER_UNIFORM_STRUCT()