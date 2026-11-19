#pragma once

#include "PipelineState/IVulkanPipelineStateProperty.h"
#include <cstdint>
#include <unordered_map>
#include "Configurations/VulkanLimitsConfiguration.h"

class VulkanRHLBuffer;
class VulkanGraphicsPipelineStateProperty;
class VulkanPipelineVertexInputState;

struct VulkanPipelineVertexStreamSource {
    VulkanRHLBuffer* m_vertexStream;
    vk::DeviceSize m_streamOffset;
};

class VulkanVertexStreamPipelineStateProperty final : public IVulkanPipelineStateProperty {
public:
    void Initialize() override { }
    void Dispose() override { }

    void Invalidate() override;
    void Reset() override;
    void Record(VulkanPipelineStateRecordContext &recordContext) override;
public:
    void InjectProperties(VulkanGraphicsPipelineStateProperty* graphicsPipelineStateProperty);

    void SetVertexStream(uint32_t streamSource, VulkanRHLBuffer* vertexBuffer, vk::DeviceSize bufferOffset);

private:
    VulkanGraphicsPipelineStateProperty* m_graphicsPipelineStateProperty = nullptr;

    std::array<vk::Buffer, Photon::Vulkan::LimitsConfiguration::g_maxVertexStreams> m_activeBufferHandles{};
    std::array<vk::DeviceSize, Photon::Vulkan::LimitsConfiguration::g_maxVertexStreams> m_activeBufferOffsets{};
    uint32_t m_bindingsCount{};
    std::unordered_map<uint32_t, VulkanPipelineVertexStreamSource> m_streams;
};