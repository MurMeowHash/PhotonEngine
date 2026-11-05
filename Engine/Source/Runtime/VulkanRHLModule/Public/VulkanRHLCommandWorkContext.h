#pragma once

#include "CoreGlobals.h"
#include "Queue/VulkanWorkContext.h"
#include "Resources/VulkanResourceTransition.h"
#include "Descriptors/VulkanDescriptorSetAllocator.h"
#include <array>
#include "Configurations/VulkanLimitsConfiguration.h"

class VulkanRHLUniformBuffer;

class VulkanRHLCommandWorkContext : public VulkanWorkContext {
public:
    [[nodiscard]] RHLPipeline GetRHLPipeline() const;
    [[nodiscard]] virtual Photon::Result Execute();
    void BeginTransition(const VulkanRHLPendingTransition& pendingTransition);
    void EndTransition(const VulkanRHLPendingTransition& pendingTransition);
    void ExecMonoTransition(const VulkanRHLPendingTransition& pendingTransition);

    [[nodiscard]] VulkanTemporaryDescriptorSetAllocator* GetDescriptorSetAllocator();

    void SetGlobalUniformBuffer(VulkanRHLUniformBuffer* rhlUniformBuffer);

protected:
    RHLPipeline m_contextPipeline{};

    [[nodiscard]] Photon::Result InitializeContext(RHLPipeline pipeline);
    [[nodiscard]] inline VulkanRHLUniformBuffer* GetGlobalUniformBuffer(uint32_t slot) const {
        assert(slot < m_globalUniformBuffers.size());
        return m_globalUniformBuffers[slot];
    }

    void ResetGlobalUniformBuffers();
private:
    VulkanTemporaryDescriptorSetAllocator* m_descriptorSetAllocator = nullptr;
    std::array<VulkanRHLUniformBuffer*, Photon::Vulkan::LimitsConfiguration::g_maxGlobalUniformBuffersSlots> m_globalUniformBuffers{};

    static VulkanPipelineImageTransitionScope CreatePipelineImageTransitionScope(const VulkanImageTransitionScope& scope,
        uint32_t queueFamily, bool ignoreStageAccess);

    void ProcessTransition(const VulkanRHLPendingTransition& pendingTransition, bool ignoreSrcStageAccess, bool ignoreDestStageAccess);
};