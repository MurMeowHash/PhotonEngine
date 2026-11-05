#pragma once

#include <unordered_map>
#include <cstdint>
#include <string_view>
#include "Resources/VulkanRHLResourceDefinitions.h"

#define SHADER_UNIFORM_MEMBER_ALIGNED(Type, Name, Alignment)                                \
    alignas(Alignment) Type Name;

#define SHADER_UNIFORM_MEMBER(Type, Name)                                                   \
alignas(Type) Type Name;

#define BEGIN_SHADER_UNIFORM_STRUCT(Type)                                                   \
    struct Type {                                                                           \
        static const VulkanRHLUniformBufferLayout& GetBufferLayout();                       \

#define END_SHADER_UNIFORM_STRUCT()                                                         \
    };

#define IMPLEMENT_SHADER_UNIFORM_LAYOUT(StructType, StaticSlot)                             \
    const VulkanRHLUniformBufferLayout& StructType::GetBufferLayout() {                     \
        static VulkanRHLUniformBufferLayout bufferLayout{sizeof(StructType), StaticSlot};   \
        return bufferLayout;                                                                \
    }

#define IMPLEMENT_SHADER_UNIFORM_STRUCT(StructType)                                         \
    IMPLEMENT_SHADER_UNIFORM_LAYOUT(StructType, UINT32_MAX)

class GlobalUniformStructBlob {
public:
    static GlobalUniformStructBlob& Get() {
        static GlobalUniformStructBlob instance;
        return instance;
    }

    [[nodiscard]] uint32_t Register(std::string_view slotName) {
        m_slots.emplace(slotName, m_registerSlotCounter);
        uint32_t slotIndex = m_registerSlotCounter;
        ++m_registerSlotCounter;
        return slotIndex;
    }

    [[nodiscard]] uint32_t FindSlot(std::string_view slotName) const {
        auto slotIterator = m_slots.find(slotName);
        if (slotIterator == m_slots.end())
            return UINT32_MAX;

        return slotIterator->second;
    }
private:
    std::unordered_map<std::string_view, uint32_t> m_slots;
    uint32_t m_registerSlotCounter = 0;
};

#define IMPLEMENT_GLOBAL_UNIFORM_STRUCT(StructType, SlotName)                               \
    static const uint32_t g_##StructType##SlotIndex =                                       \
        GlobalUniformStructBlob::Get().Register(SlotName);                                  \
                                                                                            \
    IMPLEMENT_SHADER_UNIFORM_LAYOUT(StructType, g_##StructType##SlotIndex)

#define FIND_GLOBAL_UNIFORM_SLOT(SlotName)                                                  \
    GlobalUniformStructBlob::Get().FindSlot(SlotName)