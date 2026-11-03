#pragma once

#include "VulkanRHLResourceDefinitions.h"

#define SHADER_UNIFORM_MEMBER(Type, Name, Alignment)                                        \
    alignas(Alignment) Type Name;

#define BEGIN_SHADER_UNIFORM_STRUCT(Type)                                                   \
    struct Type {                                                                           \
        const VulkanRHLUniformBufferLayout& GetBufferLayout() const;                        \

#define END_SHADER_UNIFORM_STRUCT()                                                         \
    }

#define IMPLEMENT_SHADER_UNIFORM_STRUCT(StructType)                                         \
    const VulkanRHLUniformBufferLayout& StructType::GetBufferLayout() const {               \
        static VulkanRHLUniformBufferLayout bufferLayout{sizeof(StructType)};               \
        return bufferLayout;                                                                \
    }
