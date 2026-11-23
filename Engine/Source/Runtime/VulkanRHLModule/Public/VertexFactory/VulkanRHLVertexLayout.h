#pragma once

#include "Shaders/VulkanShaderDefinitions.h"
#include "VulkanDefinitions.h"
#include <vector>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Pooling/CacheDescriptor.h"
#include "Pooling/CacheProvider.h"
#include <Resources/VulkanRHLFormat.h>

struct VulkanRHLVertexDescription {
    VulkanRHLShaderSemantic m_semantic;
    VulkanRHLFormat m_format;
    uint32_t m_streamSource;
    uint32_t m_streamOffset;

    bool operator==(const VulkanRHLVertexDescription&) const = default;
};

struct VulkanRHLStreamDescription {
    uint32_t m_streamSource;
    uint32_t m_vertexStride;
    VulkanRHLVertexInputRate m_vertexInputRate;

    bool operator==(const VulkanRHLStreamDescription&) const = default;
};

class VulkanRHLVertexLayoutDescriptor : public CacheDescriptorImmutable {
public:
    void AddVertexDescription(const VulkanRHLVertexDescription& vertexDescription);
    void AddStreamDescription(const VulkanRHLStreamDescription& streamDescription);

    const std::vector<VulkanRHLVertexDescription>& GetVertexDescriptions() const;
    const std::vector<VulkanRHLStreamDescription>& GetStreamDescriptions() const;

    bool operator==(const VulkanRHLVertexLayoutDescriptor& other) const;
protected:
    void GenerateIdentifier(CacheHasher& hasher) const override;
private:
    std::vector<VulkanRHLVertexDescription> m_vertexDescriptions;
    std::vector<VulkanRHLStreamDescription> m_streamDescriptions;
};

struct VulkanRHLVertexLayoutCreateInfo {
    VulkanRHLVertexLayoutDescriptor m_layoutDescriptor;
};

class VulkanRHLVertexLayout {
public:
    static VulkanRHLVertexLayout* Create(const VulkanRHLVertexLayoutCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);

    const std::vector<VulkanRHLVertexDescription>& GetVertexDescriptions() const;
    const std::vector<VulkanRHLStreamDescription>& GetStreamDescriptions() const;
private:
    std::vector<VulkanRHLVertexDescription> m_vertexDescriptions;
    std::vector<VulkanRHLStreamDescription> m_streamDescriptions;
};

class VulkanRHLVertexLayoutCache : public CacheProvider<VulkanRHLVertexLayout, VulkanRHLVertexLayoutDescriptor> {
protected:
    VulkanRHLVertexLayout* CreateCached(const VulkanRHLVertexLayoutDescriptor &desc, InOutCreateParams<Photon::Result>* inOutCreateParams) override;
};