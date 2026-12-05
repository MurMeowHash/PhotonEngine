#pragma once

#include <cstdint>

class VulkanRHLCommandBuffer;

enum RenderGeometryPassType : uint32_t {
    GPT_Opaque = 0u,
    GPT_Count = 1u,
};

class RenderResource {
public:
    virtual ~RenderResource() = default;

    void SetDirtyListPointer(uint32_t dirtyListPtr) {
        m_dirtyListPtr = dirtyListPtr;
    }

    [[nodiscard]] uint32_t GetDirtyListPointer() const {
        return m_dirtyListPtr;
    }

    [[nodiscard]] bool IsDirty() const {
        return m_dirtyListPtr != UINT32_MAX;
    }

    virtual void Commit([[maybe_unused]] VulkanRHLCommandBuffer* rhlCommandBuffer) {
        m_dirtyListPtr = UINT32_MAX;
    }

protected:
    RenderResource() = default;
    RenderResource(const RenderResource& other) = default;
    RenderResource(RenderResource&& other) noexcept = default;
    RenderResource& operator=(const RenderResource& other) = default;
    RenderResource& operator=(RenderResource&& other) noexcept = default;

private:
    uint32_t m_dirtyListPtr = UINT32_MAX;
};
