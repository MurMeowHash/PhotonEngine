#pragma once

#include <glm/glm.hpp>
#include "Resources/ShaderUniformStruct.h"

BEGIN_SHADER_UNIFORM_STRUCT(PerDrawData)
    SHADER_UNIFORM_MEMBER(glm::vec3, Tint, 0)
END_SHADER_UNIFORM_STRUCT()