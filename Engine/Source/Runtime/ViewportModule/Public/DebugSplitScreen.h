#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include "DebugFlyCamera.h"
#include "Rect.h"

// Testing-only helper: Ctrl+S toggles single / split view, Tab moves movement focus between split views.
class DebugSplitScreen {
public:
    static constexpr uint32_t k_maxViewsCount = 2u;

    DebugSplitScreen(const glm::vec3& position, float yaw, float pitch);

    void Update();

    [[nodiscard]] uint32_t GetViewsCount() const;
    [[nodiscard]] const DebugFlyCamera& GetViewCamera(uint32_t viewIndex) const;
    [[nodiscard]] UInt32Rect GetViewRect(uint32_t viewIndex, uint32_t viewportWidth, uint32_t viewportHeight) const;

private:
    std::array<DebugFlyCamera, k_maxViewsCount> m_cameras;
    bool m_isSplit = false;
    uint32_t m_focusedCameraIndex = 0u;

    bool m_wasToggleChordDown = false;
    bool m_wasTabDown = false;

    [[nodiscard]] uint32_t GetCameraIndex(uint32_t viewIndex) const;
};
