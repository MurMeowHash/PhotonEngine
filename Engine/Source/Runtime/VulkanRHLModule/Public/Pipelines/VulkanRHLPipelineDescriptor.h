#pragma once

#include "Pooling/CacheDescriptor.h"
#include "Shaders/VulkanRHLShader.h"
#include "VertexFactory/VulkanRHLVertexLayout.h"
#include <Resources/VulkanRHLFormat.h>

class VulkanGraphicsPipelineProvider;

struct VulkanRHLVertexShadingStage {
    VulkanRHLVertexShader* m_rhlVertexShader = nullptr;
    VulkanRHLVertexLayout* m_vertexLayout = nullptr;

    bool operator==(const VulkanRHLVertexShadingStage&) const = default;

    VulkanRHLVertexShadingStage& SetVertexShader(VulkanRHLVertexShader* rhlVertexShader) {
        m_rhlVertexShader = rhlVertexShader;
        return *this;
    }

    VulkanRHLVertexShadingStage& SetVertexLayout(VulkanRHLVertexLayout* vertexLayout) {
        m_vertexLayout = vertexLayout;
        return *this;
    }
};

struct VulkanRHLPrimitiveAssemblyStage {
    Photon::Vulkan::RHLPrimitiveType m_primitiveType{};

    bool operator==(const VulkanRHLPrimitiveAssemblyStage&) const = default;

    VulkanRHLPrimitiveAssemblyStage& SetPrimitiveType(Photon::Vulkan::RHLPrimitiveType primitiveType) {
        m_primitiveType = primitiveType;
        return *this;
    }
};

struct VulkanRHLFragmentShadingStage {
    VulkanRHLFragmentShader* m_rhlFragmentShader = nullptr;

    bool operator==(const VulkanRHLFragmentShadingStage&) const = default;

    VulkanRHLFragmentShadingStage& SetFragmentShader(VulkanRHLFragmentShader* rhlFragmentShader) {
        m_rhlFragmentShader = rhlFragmentShader;
        return *this;
    }
};

struct VulkanRHLPresentationStage {
    std::vector<VulkanRHLFormat> m_colorAttachments;
    VulkanRHLFormat m_depthAttachment = VulkanRHLFormat::F_None;

    bool operator==(const VulkanRHLPresentationStage&) const = default;

    VulkanRHLPresentationStage& AddColorAttachment(VulkanRHLFormat colorAttachment) {
        m_colorAttachments.push_back(colorAttachment);
        return *this;
    }

    VulkanRHLPresentationStage& SetDepthAttachment(VulkanRHLFormat depthAttachment) {
        m_depthAttachment = depthAttachment;
        return *this;
    }
};

class VulkanRHLRasterDescriptor : public CacheDescriptorImmutable {
    friend class VulkanRHLGraphicsPipelineDescriptor;
public:
    VulkanRHLRasterDescriptor& AddVertexStage(const VulkanRHLVertexShadingStage& vertexShadingStage) {
        m_vertexShadingStage = vertexShadingStage;
        return *this;
    }

    VulkanRHLRasterDescriptor& AddPrimitiveAssemblyStage(const VulkanRHLPrimitiveAssemblyStage& primitiveAssemblyStage) {
        m_primitiveAssemblyStage = primitiveAssemblyStage;
        return *this;
    }

    VulkanRHLRasterDescriptor& AddFragmentStage(const VulkanRHLFragmentShadingStage& fragmentShadingStage) {
        m_fragmentShadingStage = fragmentShadingStage;
        return *this;
    }

protected:
    void GenerateIdentifier(CacheHasher& hasher) const override {
        hasher.Combine(static_cast<const void*>(m_vertexShadingStage.m_rhlVertexShader))
            .Combine(static_cast<const void*>(m_vertexShadingStage.m_vertexLayout))
            .Combine(m_primitiveAssemblyStage.m_primitiveType)
            .Combine(static_cast<const void*>(m_fragmentShadingStage.m_rhlFragmentShader));
    }

private:
    VulkanRHLVertexShadingStage m_vertexShadingStage;
    VulkanRHLPrimitiveAssemblyStage m_primitiveAssemblyStage;
    VulkanRHLFragmentShadingStage m_fragmentShadingStage;
};

class VulkanRHLGraphicsPipelineDescriptor : public CacheDescriptorImmutable {
    friend class VulkanGraphicsPipelineProvider;
public:
    bool operator==(const VulkanRHLGraphicsPipelineDescriptor& other) const {
        return m_vertexShadingStage == other.m_vertexShadingStage
            && m_primitiveAssemblyStage == other.m_primitiveAssemblyStage
            && m_fragmentShadingStage == other.m_fragmentShadingStage
            && m_presentationStage == other.m_presentationStage;
    }

public:
    VulkanRHLGraphicsPipelineDescriptor& AddVertexStage(const VulkanRHLVertexShadingStage& vertexShadingStage) {
        m_vertexShadingStage = vertexShadingStage;
        return *this;
    }

    VulkanRHLGraphicsPipelineDescriptor& AddPrimitiveAssemblyStage(const VulkanRHLPrimitiveAssemblyStage& primitiveAssemblyStage) {
        m_primitiveAssemblyStage = primitiveAssemblyStage;
        return *this;
    }

    VulkanRHLGraphicsPipelineDescriptor& AddFragmentStage(const VulkanRHLFragmentShadingStage& fragmentShadingStage) {
        m_fragmentShadingStage = fragmentShadingStage;
        return *this;
    }

    VulkanRHLGraphicsPipelineDescriptor& AddPresentationStage(const VulkanRHLPresentationStage& presentationStage) {
        m_presentationStage = presentationStage;
        return *this;
    }

    VulkanRHLGraphicsPipelineDescriptor& FromRasterDescriptor(const VulkanRHLRasterDescriptor& rasterDescriptor) {
        m_vertexShadingStage = rasterDescriptor.m_vertexShadingStage;
        m_primitiveAssemblyStage = rasterDescriptor.m_primitiveAssemblyStage;
        m_fragmentShadingStage = rasterDescriptor.m_fragmentShadingStage;
        m_rasterHash = rasterDescriptor.GetIdentifier();
        return *this;
    }

protected:
    void GenerateIdentifier(CacheHasher& hasher) const override {
        if (m_rasterHash != 0ull) {
            hasher.FromHash(m_rasterHash);
        } else {
            hasher.Combine(static_cast<const void*>(m_vertexShadingStage.m_rhlVertexShader))
                .Combine(static_cast<const void*>(m_vertexShadingStage.m_vertexLayout))
                .Combine(m_primitiveAssemblyStage.m_primitiveType)
                .Combine(static_cast<const void*>(m_fragmentShadingStage.m_rhlFragmentShader));
        }

        hasher.CombineRange(m_presentationStage.m_colorAttachments)
            .Combine(m_presentationStage.m_depthAttachment);
    }

private:
    VulkanRHLVertexShadingStage m_vertexShadingStage;
    VulkanRHLPrimitiveAssemblyStage m_primitiveAssemblyStage;
    VulkanRHLFragmentShadingStage m_fragmentShadingStage;
    VulkanRHLPresentationStage m_presentationStage;

    size_t m_rasterHash = 0ull;
};
