#pragma once

#include <cstdint>
#include "VulkanRHLVertexLayout.h"

class VulkanRHLBuffer;

struct VulkanRHLVertexStream {
    uint32_t m_streamSource;
    VulkanRHLBuffer* m_streamBuffer;
    uint64_t m_streamOffset;
};

struct VulkanRHLVertexInputInitializeInfo {
    VulkanRHLVertexLayout* m_vertexLayout;
    std::vector<VulkanRHLVertexStream> m_vertexStreams;
};

class VulkanRHLVertexInput {
public:
    VulkanRHLVertexInput() = default;
    explicit VulkanRHLVertexInput(const VulkanRHLVertexInputInitializeInfo& createInfo);
    [[nodiscard]] const std::vector<VulkanRHLVertexStream>& GetStreams() const;
    [[nodiscard]] VulkanRHLVertexLayout* GetVertexLayout() const;
private:
    VulkanRHLVertexLayout* m_vertexLayout = nullptr;
    std::vector<VulkanRHLVertexStream> m_vertexStreams;
};