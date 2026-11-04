#pragma once

#include "RenderData/RenderTarget.h"
#include <cstdint>

class VulkanRHLCommandBufferImmediate;

class Viewport : public RenderTarget {
public:
    [[nodiscard]] uint32_t GetWidth() const;
    [[nodiscard]] uint32_t GetHeight() const;

    virtual void ChangeSize(uint32_t width, uint32_t height);
    [[nodiscard]] virtual bool BeginRendering(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) = 0;
    virtual void EndRendering(VulkanRHLCommandBufferImmediate* rhlCommandBuffer) = 0;
private:
    uint32_t m_width{};
    uint32_t m_height{};
};