#pragma once

#include <cstdint>
#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include <glm/glm.hpp>
#include <array>
#include <cstring>
#include "Shaders/VulkanShaderDefinitions.h"
#include <span>
#include "Resources/VulkanRHLFormat.h"

#define RENDER_CORE_MAX_DEFAULT_VALUE_SIZE sizeof(glm::vec4)
#define RENDER_CORE_CHANNEL_GROUPS_COUNT 3

class VulkanDynamicRHL;
class VulkanRHLBuffer;
class VulkanRHLCommandBuffer;
class VulkanRHLVertexInput;

struct RenderMeshChannelStaticData {
    VulkanRHLShaderSemanticType m_shaderSemanticType;
    VulkanRHLFormat m_rhlFormat;
    uint32_t m_expectedElementSize;
    std::array<std::byte, RENDER_CORE_MAX_DEFAULT_VALUE_SIZE> m_defaultValue;

    template<typename T>
    [[nodiscard]] static RenderMeshChannelStaticData MakeTypedStaticData(VulkanRHLShaderSemanticType shaderSemanticType,
        VulkanRHLFormat rhlFormat, uint32_t expectedElementSize, const T& defaultValue) {
        RenderMeshChannelStaticData channelData{};
        const uint32_t valueSize = sizeof(T);
        assert(valueSize <= RENDER_CORE_MAX_DEFAULT_VALUE_SIZE);
        channelData.m_shaderSemanticType = shaderSemanticType;
        channelData.m_rhlFormat = rhlFormat;
        channelData.m_expectedElementSize = expectedElementSize;
        std::memcpy(channelData.m_defaultValue.data(), &defaultValue, valueSize);
        return channelData;
    }
};

enum RenderMeshChannelType : uint32_t {
    RMC_Positions = 0u,
    RMC_TexCoords = 1u,
    RMC_Colors = 2u,

    RMC_Count = 3u,
};

struct RenderMeshChannelDefaultVertexBufferCreateInfo {
    VulkanDynamicRHL* m_dynamicRHL;
    VulkanRHLCommandBuffer* m_rhlCommandBuffer;
};

struct RenderMeshChannelDefaultVertexBufferSlice {
    VulkanRHLBuffer* m_vertexBuffer;
    uint32_t m_offset;
};

class RenderMeshChannelDefaultVertexBuffer {
public:
    ~RenderMeshChannelDefaultVertexBuffer();
    static RenderMeshChannelDefaultVertexBuffer* Create(const RenderMeshChannelDefaultVertexBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
    [[nodiscard]] RenderMeshChannelDefaultVertexBufferSlice GetChannelDefaultVertexData(RenderMeshChannelType channel) const;
private:
    VulkanRHLBuffer* m_vertexBuffer{};

    void FillBufferDefaultData(VulkanRHLCommandBuffer* rhlCommandBuffer);
};

struct RenderMeshChannelTypeGroup {
    std::vector<RenderMeshChannelType> m_packedMeshChannels;
};

namespace RenderCore {
    extern std::array<RenderMeshChannelStaticData, RenderMeshChannelType::RMC_Count> g_renderMeshChannelData;
    extern std::array<RenderMeshChannelTypeGroup, RENDER_CORE_CHANNEL_GROUPS_COUNT> g_renderMeshChannelGroups;
    inline RenderMeshChannelDefaultVertexBuffer* g_renderMeshDefaultVertexBuffer = nullptr;
}

template<typename T>
struct RenderMeshChannelInput {
    std::span<const T> m_dataView;
};

struct RenderMeshChannel {
    std::span<const std::byte> m_dataView;
};

class RenderMeshDescription {
public:
    template<typename T>
    void SetMeshChannelData(RenderMeshChannelType channelType, const RenderMeshChannelInput<T>& channelInput) {
        assert(channelType < m_channels.size());
        assert(RenderCore::g_renderMeshChannelData[channelType].m_expectedElementSize == sizeof(T));
        if (m_vertexCount == UINT32_MAX)
            m_vertexCount = channelInput.m_dataView.size();
        else
            assert(m_vertexCount == channelInput.m_dataView.size());

        m_channels[channelType].m_dataView = std::as_bytes(channelInput.m_dataView);
    }

    void SetMeshIndices(std::span<const uint32_t> meshIndices);
    void SetMeshIndices(std::span<const uint16_t> meshIndices);

    [[nodiscard]] bool HasChannel(RenderMeshChannelType channelType) const;
    [[nodiscard]] const RenderMeshChannel& GetChannel(RenderMeshChannelType channelType) const;
    [[nodiscard]] uint32_t GetVertexCount() const;
    [[nodiscard]] std::span<const std::byte> GetMeshIndices() const;
    [[nodiscard]] uint32_t GetMeshIndexElementSize() const;
private:
    std::array<RenderMeshChannel, RenderMeshChannelType::RMC_Count> m_channels{};
    std::span<const std::byte> m_meshIndices{};
    uint32_t m_meshIndexElementSize{};
    uint32_t m_vertexCount = UINT32_MAX;
};

struct RenderMeshBakeDataCreateInfo {
    const RenderMeshDescription* m_meshDescription;
};

struct RenderMeshStreamData {
    std::vector<RenderMeshChannelType> m_channels;
    std::vector<std::byte> m_channelsAccumulatedData;
    uint32_t m_channelsAccumulatedElementSize;
    bool m_hasChannelsData;
};

struct RenderMeshIndexData {
    std::vector<std::byte> m_data;
    uint32_t m_elementSize;
};

class RenderMeshBakeData {
public:
    explicit RenderMeshBakeData(const RenderMeshBakeDataCreateInfo& createInfo);
    [[nodiscard]] const std::vector<RenderMeshStreamData>& GetMeshStreams() const;
    [[nodiscard]] const RenderMeshIndexData& GetMeshIndices() const;

private:
    std::vector<RenderMeshStreamData> m_meshStreams;
    RenderMeshIndexData m_meshIndices;
};

struct RenderMeshCreateInfo {
    const RenderMeshBakeData* m_meshBakeData;
};

class VulkanRHLVertexLayoutDescriptor;

class RenderMesh {
public:
    ~RenderMesh();
    static RenderMesh* Create(const RenderMeshCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    [[nodiscard]] VulkanRHLVertexInput* GetVertexInput() const {
        return m_vertexInput;
    }

    [[nodiscard]] VulkanRHLBuffer* GetIndexBuffer() const {
        return m_indexBuffer;
    }

    [[nodiscard]] uint32_t GetIndexCount() const {
        return m_indexCount;
    }

private:
    std::vector<VulkanRHLBuffer*> m_vertexBuffers{};
    VulkanRHLVertexInput* m_vertexInput = nullptr;
    VulkanRHLBuffer* m_indexBuffer = nullptr;
    uint32_t m_indexCount{};

    static void AddVertexAttributeDescription(VulkanRHLVertexLayoutDescriptor& vertexLayoutDescriptor,
        RenderMeshChannelType channelType, uint32_t streamSource, uint32_t& vertexAttributeOffset);
};
