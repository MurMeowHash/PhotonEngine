#pragma once

#include <unordered_map>
#include <cstdint>
#include <string_view>
#include "Resources/VulkanRHLResourceDefinitions.h"
#include <span>
#include <array>

class VulkanRHLTexture;
class VulkanRHLSampler;

#define FIND_UNIFORM_STRUCT(structName) UniformStructBlob::Get().FindStructLayout(structName)

#define BEGIN_SHADER_UNIFORM_STRUCT(type)                                                                   \
struct type {                                                                                               \
    private:                                                                                                \
        using zzThisStructType = type;                                                                      \
        static UniformStructBlobRegistrar s_uniformStructBlobRegistrar;                                     \
        static constexpr int zzMemberStart = __COUNTER__;                                                   \
    public:                                                                                                 \
        static const VulkanRHLUniformBufferLayout* GetBufferLayout();                                       \
        template<int> struct zzMemberTag {};

#define END_SHADER_UNIFORM_STRUCT()                                                                         \
    static constexpr int zzMemberCount = __COUNTER__ - zzMemberStart - 1;                                   \
};

#define ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_BASE(type, name, memberOffset)                           \
    static VulkanRHLUniformBufferMember zzGetMemberMetaData(zzMemberTag<__COUNTER__ - zzMemberStart - 1>) { \
        return VulkanRHLUniformBufferMember(                                                                \
            #name,                                                                                          \
            VulkanRHL::DeduceUniformMemberType<type>(),                                                     \
            memberOffset,                                                                                   \
            UINT32_MAX                                                                                      \
        );                                                                                                  \
    }

#define ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_CONSTANT(type, name)                                     \
    ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_BASE(                                                        \
        type,                                                                                               \
        name,                                                                                               \
        static_cast<uint32_t>(offsetof(zzThisStructType, name))                                             \
    )

#define ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_RESOURCE(type, name)                                     \
    ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_BASE(type, name, 0u)

#define SHADER_UNIFORM_MEMBER_ALIGNED(type, name, alignment)                                                \
    alignas(alignment) type name;                                                                           \
    ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_CONSTANT(type, name)

#define SHADER_UNIFORM_MEMBER(type, name)                                                                   \
    alignas(type) type name;                                                                                \
    ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_CONSTANT(type, name)

#define SHADER_UNIFORM_RESOURCE(type, name)                                                                 \
    ZZ_DECLARE_SHADER_UNIFORM_MEMBER_META_DATA_RESOURCE(type, name)

#define SHADER_UNIFORM_SAMPLED_TEXTURE(name)                                                                \
    SHADER_UNIFORM_RESOURCE(VulkanRHLTexture*, name)                                                        \
    SHADER_UNIFORM_RESOURCE(VulkanRHLSampler*, name##Sampler)

#define IMPLEMENT_SHADER_UNIFORM_STRUCT_BASE(structType, structName, globalSlot)                            \
    const VulkanRHLUniformBufferLayout* structType::GetBufferLayout() {                                     \
        static const auto structMetaData = VulkanRHL::CollectUniformStructMetaData<structType>(             \
            std::make_integer_sequence<int, structType::zzMemberCount>{});                                  \
        static VulkanRHLUniformBufferLayout bufferLayout{                                                   \
            std::is_empty_v<structType> ? 0u : static_cast<uint32_t>(sizeof(structType)),                   \
            globalSlot,                                                                                     \
            structMetaData.m_members,                                                                       \
            structMetaData.m_resourceIndices                                                                \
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


template<size_t TMembersCount>
struct UniformStructMetaData {
    std::array<VulkanRHLUniformBufferMember, TMembersCount> m_members;
    std::vector<uint32_t> m_resourceIndices;
};

namespace VulkanRHL {
    [[nodiscard]] inline bool IsMemberResource(const VulkanRHLUniformBufferMember& member) {
        switch (member.m_type) {
            case VulkanRHLUniformBufferMemberType::Texture:
            case VulkanRHLUniformBufferMemberType::Sampler:
                return true;
            default:
                return false;
        }
    }

    template<typename TUniformStruct, int...I>
    UniformStructMetaData<sizeof...(I)> CollectUniformStructMetaData(std::integer_sequence<int, I...>) {
        UniformStructMetaData<sizeof...(I)> structMetaData{
            {TUniformStruct::zzGetMemberMetaData(typename TUniformStruct::template zzMemberTag<I>{})...},
            {}
        };

        for (uint32_t memberIndex = 0u; memberIndex < structMetaData.m_members.size(); memberIndex++) {
            VulkanRHLUniformBufferMember& member = structMetaData.m_members[memberIndex];
            if (!IsMemberResource(member))
                continue;

            member.m_resourceIndexListIndex = static_cast<uint32_t>(structMetaData.m_resourceIndices.size());
            structMetaData.m_resourceIndices.emplace_back(memberIndex);
        }

        return structMetaData;
    }
}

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

template<typename TUniformStruct>
concept LayoutableUniformStruct = requires(const TUniformStruct& object) {
    { object.GetBufferLayout() } -> std::same_as<const VulkanRHLUniformBufferLayout*>;
};