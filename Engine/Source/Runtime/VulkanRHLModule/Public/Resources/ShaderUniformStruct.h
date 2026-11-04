#pragma once

#include "VulkanRHLResourceDefinitions.h"

#define SHADER_UNIFORM_MEMBER_ALIGNED(Type, Name, Alignment)                                \
    alignas(Alignment) Type Name;

#define SHADER_UNIFORM_MEMBER(Type, Name)                                                   \
alignas(Type) Type Name;

#define BEGIN_SHADER_UNIFORM_STRUCT(Type)                                                   \
    struct Type {                                                                           \
        static const VulkanRHLUniformBufferLayout& GetBufferLayout();                       \

#define END_SHADER_UNIFORM_STRUCT()                                                         \
    };

#define IMPLEMENT_SHADER_UNIFORM_STRUCT(StructType)                                         \
    const VulkanRHLUniformBufferLayout& StructType::GetBufferLayout() {                     \
        static VulkanRHLUniformBufferLayout bufferLayout{sizeof(StructType)};               \
        return bufferLayout;                                                                \
    }
