#pragma once

#include "CoreGlobals.h"
#include "Device/VulkanDevice.h"
#include "Instance/VulkanInstance.h"
#include "Viewport/VulkanRHLViewport.h"
#include "VulkanRHLCommandBuffer.h"
#include "VulkanGlobals.h"
#include "Resources/VulkanResourceTransition.h"
#include "Systems/IVulkanRHLSystem.h"
#include <memory>
#include "VertexFactory/VulkanRHLVertexLayout.h"
#include "VertexFactory/VulkanRHLVertexInput.h"
#include "Resources/VulkanRHLBuffer.h"
#include "Resources/VulkanRHLTexture.h"
#include "Resources/VulkanRHLSampler.h"
#include "Resources/ShaderUniformStruct.h"

struct VulkanDynamicRHLCreateInfo {

};

struct VulkanRHLVertexInputCreateInfo {
    VulkanRHLVertexLayoutDescriptor m_vertexLayoutDescriptor;
    std::vector<VulkanRHLVertexStream> m_vertexStreams;
};

class VulkanRHLFactory;

class VulkanDynamicRHL {
    friend class VulkanRHLFactory;
public:
    ~VulkanDynamicRHL();
    [[nodiscard]] VulkanRHLViewport* CreateRHLViewport(const RHLViewportCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) const;

    [[nodiscard]] VulkanRHLBuffer* CreateRHLBuffer(const RHLBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) const;

    template<LayoutableUniformStruct TUniformStruct>
    [[nodiscard]] VulkanRHLUniformBuffer* CreateRHLUniformBuffer(const RHLUniformBufferCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) const {
        VulkanRHLUniformBufferCreateInfo vulkanCreateInfo{};
        vulkanCreateInfo.m_vulkanDevice = m_vulkanDevice;
        vulkanCreateInfo.m_rhlInfo = createInfo;
        vulkanCreateInfo.m_bufferLayout = TUniformStruct::GetBufferLayout();
        return VulkanRHLUniformBuffer::Create(vulkanCreateInfo, inOutCreateParams);
    }

    [[nodiscard]] VulkanRHLUniformBuffer* CreateRHLUniformBuffer(const RHLUniformBufferExplicitCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) const;

    [[nodiscard]] VulkanRHLTexture* CreateRHLTexture(const RHLTextureCreateInfo& createInfo,
        InOutCreateParams<Photon::Result>* inOutCreateParams = nullptr) const;

    [[nodiscard]] VulkanRHLSampler* PoolRHLSampler(const VulkanRHLSamplerDescriptor& desc) const;

    void Tick() const;
    [[nodiscard]] VulkanDevice* GetVulkanDevice() const;
    [[nodiscard]] VulkanInstance* GetVulkanInstance() const;
    [[nodiscard]] VulkanRHLPendingTransition CreateTransition(const VulkanRHLResourceTransitionRequestBatch& transitionRequests) const;
    [[nodiscard]] VulkanRHLVertexInput* CreateVertexInput(const VulkanRHLVertexInputCreateInfo& createInfo) const;
    [[nodiscard]] VulkanRHLVertexLayout* PoolRHLVertexLayout(const VulkanRHLVertexLayoutDescriptor& desc) const;
    [[nodiscard]] const VulkanRHLFormatInfo& QueryTextureFormatInfo(VulkanRHLFormat rhlFormat, VulkanRHLTextureUsage rhlUsage) const;
private:
    VulkanInstance* m_vulkanInstance = nullptr;
    VulkanDevice* m_vulkanDevice = nullptr;
    std::vector<std::unique_ptr<IVulkanRHLSystem>> m_rhlSystems;
    VulkanRHLVertexLayoutCache* m_vertexLayoutCache = nullptr;
    VulkanRHLSamplerCache* m_samplerCache = nullptr;

    [[nodiscard]] Photon::Result Create([[maybe_unused]] const VulkanDynamicRHLCreateInfo& createInfo);

    [[nodiscard]] Photon::Result CreateVulkanInstance();
    [[nodiscard]] Photon::Result CreateVulkanDevice();

    void SetUpRHLSystems();

    template<std::derived_from<IVulkanRHLSystem> TSystem>
    void AddRHLSystem() {
        m_rhlSystems.emplace_back(std::make_unique<TSystem>());
    }
};
