#pragma once

#include "FactoryGlobals.h"
#include "CoreGlobals.h"
#include "Resources/VulkanRHLResourceDefinitions.h"
#include <glm/glm.hpp>
#include <span>
#include "Configurations/VulkanLimitsConfiguration.h"
#include <stdexcept>

class VulkanRHLTexture;
class VulkanRHLSampler;
class VulkanRHLUniformResourceTableWrite;

enum class RenderTextureShape : uint32_t {
    T_2D = static_cast<uint32_t>(VulkanRHLTextureType::T_2D),
    T_Cube = static_cast<uint32_t>(VulkanRHLTextureType::T_Cube),
};

enum class RenderTextureSourceFormat {
    R8G8B8A8 = 0,
};

namespace RenderCore {
    [[nodiscard]] inline VulkanRHLFormat ConstructRHLFormat(RenderTextureSourceFormat sourceFormat, bool useSrgb) {
        switch (sourceFormat) {
            case RenderTextureSourceFormat::R8G8B8A8:
                return useSrgb ? VulkanRHLFormat::FE_R8G8B8A8_Srgb : VulkanRHLFormat::FE_R8G8B8A8_UNorm;
            default:
                throw std::runtime_error("");
        }
    }

    [[nodiscard]] inline bool UsesImplicitLayersCount(RenderTextureShape shape) {
        return shape == RenderTextureShape::T_2D || shape == RenderTextureShape::T_Cube;
    }

    [[nodiscard]] inline uint32_t DeriveLayersCount(RenderTextureShape shape) {
        switch (shape) {
            case RenderTextureShape::T_2D:
                return 1u;
            case RenderTextureShape::T_Cube:
                return 6u;
            default:
                return UINT32_MAX;
        }
    }
}

enum class RenderTextureSampleFilter : uint32_t {
    Point = static_cast<uint32_t>(VulkanRHLSampleFilter::Point),
    Bilinear = static_cast<uint32_t>(VulkanRHLSampleFilter::Bilinear),
    Trilinear = static_cast<uint32_t>(VulkanRHLSampleFilter::Trilinear),
};

enum class RenderTextureSampleAddressMode : uint32_t {
    Repeat = static_cast<uint32_t>(VulkanRHLSampleAddressMode::Repeat),
    ClampToEdge = static_cast<uint32_t>(VulkanRHLSampleAddressMode::ClampToEdge),
};

struct RenderTextureSubresource {
    std::span<const std::byte> m_subresourceData;
    uint32_t m_mip;
    uint32_t m_layer;
};

struct RenderTextureDescription {
    RenderTextureShape m_shape;
    RenderTextureSourceFormat m_sourceFormat;
    glm::u32vec2 m_extent;
    uint32_t m_depth;
    uint32_t m_mipsCount;
    uint32_t m_layersCount;
    bool m_useSrgb;
    std::span<const RenderTextureSubresource> m_subresourceView;
};

struct RenderTextureBakeDataCreateInfo {
    const RenderTextureDescription* m_textureDescription;
};

class RenderTextureBakeData {
public:
    explicit RenderTextureBakeData(const RenderTextureBakeDataCreateInfo& createInfo);

    [[nodiscard]] RenderTextureShape GetShape() const {
        return m_shape;
    }

    [[nodiscard]] VulkanRHLFormat GetRHLFormat() const {
        return m_rhlFormat;
    }

    [[nodiscard]] glm::u32vec3 GetExtent() const {
        return m_extent;
    }

    [[nodiscard]] uint32_t GetMipsCount() const {
        return m_mipsCount;
    }

    [[nodiscard]] uint32_t GetLayersCount() const {
        return m_layersCount;
    }

    [[nodiscard]] const std::vector<std::byte>& GetMipTexelData(uint32_t mip) const {
        return m_mipTexelData[mip];
    }

private:
    RenderTextureShape m_shape;
    VulkanRHLFormat m_rhlFormat;
    glm::u32vec3 m_extent;
    uint32_t m_mipsCount;
    uint32_t m_layersCount;
    std::array<std::vector<std::byte>, Photon::Vulkan::LimitsConfiguration::g_maxMipMaps> m_mipTexelData;
};

struct RenderTextureSampleDescription {
    RenderTextureSampleFilter m_filter;
    RenderTextureSampleAddressMode m_addressU;
    RenderTextureSampleAddressMode m_addressV;
    RenderTextureSampleAddressMode m_addressW;
};

class RenderShaderResource {
public:
    virtual ~RenderShaderResource() = default;
};

class RenderTexture : public RenderShaderResource {
public:
    ~RenderTexture() override;

    [[nodiscard]] VulkanRHLTexture* GetRHLTexture() const {
        return m_rhlTexture;
    }

    [[nodiscard]] VulkanRHLSampler* GetRHLSampler() const {
        return m_rhlSampler;
    }

protected:
    VulkanRHLTexture* m_rhlTexture = nullptr;

    struct RenderTextureInternalCreateInfo {
        RenderTextureShape m_shape;
        VulkanRHLFormat m_rhlFormat;
        glm::u32vec3 m_extent;
        uint32_t m_mipsCount;
        uint32_t m_layersCount;
        VulkanRHLTextureUsage m_rhlAdditionalTextureUsage;
        VulkanRHLPipelineUsage m_initialPipelineUsage;
        RenderTextureSampleDescription m_sampleDescription;
    };

    template<std::derived_from<RenderTexture> TTexture>
    [[nodiscard]] static TTexture* Create(const RenderTextureInternalCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) {
        TTexture* instance = Photon::AllocateObject<TTexture>(inOutCreateParams);
        Photon::Result createResult = instance->CreateInternal(createInfo);
        Photon::PushResult(createResult, inOutCreateParams);
        return instance;
    }

private:
    VulkanRHLSampler* m_rhlSampler = nullptr;

    [[nodiscard]] Photon::Result CreateInternal(const RenderTextureInternalCreateInfo& createInfo);
};

struct RenderBakedTextureCreateInfo {
    const RenderTextureBakeData* m_textureBakeData;
    RenderTextureSampleDescription m_sampleDescription;
};

class RenderBakedTexture final : public RenderTexture {
public:
    static RenderBakedTexture* Create(const RenderBakedTextureCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr);
};
