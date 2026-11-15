#pragma once

#include <unordered_map>
#include <cstdint>
#include <string_view>
#include "Resources/VulkanRHLResourceDefinitions.h"
#include <span>
#include <type_traits>

class UniformStructBlob {
public:
    static UniformStructBlob& Get() {
        static UniformStructBlob instance;
        return instance;
    }

    void Register(std::string_view structName, const VulkanRHLUniformBufferLayout* bufferLayout) {
        m_structs.emplace(structName, bufferLayout);
    }

    [[nodiscard]] uint32_t ReserveGlobalSlot() {
        return m_globalSlotPtr++;
    }

    [[nodiscard]] const VulkanRHLUniformBufferLayout* FindStructLayout(std::string_view structName) {
        auto structIterator = m_structs.find(structName);
        if (structIterator == m_structs.end())
            return nullptr;

        return structIterator->second;
    }
private:
    std::unordered_map<std::string_view, const VulkanRHLUniformBufferLayout*> m_structs;
    uint32_t m_globalSlotPtr = 0;
};

struct UniformStructBlobRegistrar {
    UniformStructBlobRegistrar(std::string_view structName, const VulkanRHLUniformBufferLayout* bufferLayout) {
        UniformStructBlob::Get().Register(structName, bufferLayout);
    }
};

#define FIND_UNIFORM_STRUCT(structName)                                                                     \
UniformStructBlob::Get().FindStructLayout(structName)

template<typename TUniformStruct>
concept LayoutableUniformStruct = requires(const TUniformStruct& object) {
    { object.GetBufferLayout() } -> std::same_as<const VulkanRHLUniformBufferLayout*>;
};

#define SHADER_UNIFORM_MEMBER_ALIGNED(type, name, alignment)                                                \
    alignas(alignment) type name;

#define SHADER_UNIFORM_MEMBER(type, name)                                                                   \
    alignas(type) type name;

#define SHADER_UNIFORM_SAMPLER(name)                                                                        \
    VulkanRHLUniformBufferResource(std::string_view(#name), VulkanRHLUniformBufferMemberType::Sampler),

#define SHADER_UNIFORM_TEXTURE(name)                                                                        \
    VulkanRHLUniformBufferResource(std::string_view(#name), VulkanRHLUniformBufferMemberType::Texture),

#define BEGIN_SHADER_UNIFORM_RESOURCES()                                                                    \
    static constexpr VulkanRHLUniformBufferResource s_bufferResources[] = {

#define END_SHADER_UNIFORM_RESOURCES()                                                                      \
    };

#define BEGIN_SHADER_UNIFORM_STRUCT(type)                                                                   \
    struct type {                                                                                           \
        private:                                                                                            \
            static UniformStructBlobRegistrar s_uniformStructBlobRegistrar;                                 \
        public:                                                                                             \
            static const VulkanRHLUniformBufferLayout* GetBufferLayout();

#define END_SHADER_UNIFORM_STRUCT()                                                                         \
    };

namespace VulkanRHL {
    template<typename TUniformStruct>
    constexpr std::span<const VulkanRHLUniformBufferResource> GetUniformStructResources() {
        if constexpr (requires { TUniformStruct::s_bufferResources; })
            return TUniformStruct::s_bufferResources;
        else
            return {};
    }
}

#define IMPLEMENT_SHADER_UNIFORM_STRUCT_BASE(structType, structName, globalSlot)                            \
    const VulkanRHLUniformBufferLayout* structType::GetBufferLayout() {                                     \
        static VulkanRHLUniformBufferLayout bufferLayout{                                                   \
            std::is_empty_v<structType> ? 0u : static_cast<uint32_t>(sizeof(structType)),                   \
            globalSlot,                                                                                     \
            VulkanRHL::GetUniformStructResources<structType>()                                              \
        };                                                                                                  \
        return &bufferLayout;                                                                               \
    }                                                                                                       \
    UniformStructBlobRegistrar structType::s_uniformStructBlobRegistrar(structName,                         \
                                                                        structType::GetBufferLayout());

#define IMPLEMENT_SHADER_UNIFORM_STRUCT(structType, structName)                                             \
    IMPLEMENT_SHADER_UNIFORM_STRUCT_BASE(structType, structName, UINT32_MAX)

#define IMPLEMENT_GLOBAL_SHADER_UNIFORM_STRUCT(structType, structName)                                      \
    static const uint32_t g_##structType##SlotIndex = UniformStructBlob::Get().ReserveGlobalSlot();         \
    IMPLEMENT_SHADER_UNIFORM_STRUCT_BASE(structType, structName, g_##structType##SlotIndex)
