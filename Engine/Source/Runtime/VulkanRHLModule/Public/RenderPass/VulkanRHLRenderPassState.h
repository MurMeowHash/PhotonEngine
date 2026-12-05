#pragma once

#include "Resources/VulkanRHLTexture.h"
#include <vector>
#include <cstdint>
#include <optional>

struct VulkanRHLRenderPassStateAttachment {
    VulkanRHLTexture* m_rhlTexture;
};

class VulkanRHLRenderPassState {
public:
    void SetColorAttachmentsCount(uint32_t attachmentsCount) {
        m_colorAttachments.reserve(attachmentsCount);
    }

    void AddColorAttachment(const VulkanRHLRenderPassStateAttachment& colorAttachment) {
        m_colorAttachments.emplace_back(colorAttachment);
    }

    void SetDepthAttachment(const VulkanRHLRenderPassStateAttachment& depthAttachment) {
        m_depthAttachment = depthAttachment;
    }

    void Clear() {
        m_colorAttachments.clear();
        m_depthAttachment.reset();
    }

    [[nodiscard]] bool IsEmpty() const {
        return m_colorAttachments.empty() && !m_depthAttachment.has_value();
    }

    [[nodiscard]] uint32_t GetColorAttachmentsCount() const {
        return m_colorAttachments.size();
    }

    [[nodiscard]] const VulkanRHLRenderPassStateAttachment& GetColorAttachment(uint32_t attachmentIndex) const {
        assert(attachmentIndex < m_colorAttachments.size());
        return m_colorAttachments[attachmentIndex];
    }

    [[nodiscard]] bool HasDepthAttachment() const {
        return m_depthAttachment.has_value();
    }

    [[nodiscard]] const VulkanRHLRenderPassStateAttachment& GetDepthAttachment() const {
        return m_depthAttachment.value();
    }

private:
    std::vector<VulkanRHLRenderPassStateAttachment> m_colorAttachments;
    std::optional<VulkanRHLRenderPassStateAttachment> m_depthAttachment{};
};
