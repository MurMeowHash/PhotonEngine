#include "../Public/DebugSplitScreen.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {
    bool IsKeyDown(int virtualKey) {
        return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
    }

    bool IsApplicationFocused() {
        HWND foregroundWindow = GetForegroundWindow();
        if (foregroundWindow == nullptr)
            return false;

        DWORD foregroundProcessId = 0;
        GetWindowThreadProcessId(foregroundWindow, &foregroundProcessId);
        return foregroundProcessId == GetCurrentProcessId();
    }
}

DebugSplitScreen::DebugSplitScreen(const glm::vec3& position, float yaw, float pitch)
: m_cameras{DebugFlyCamera(position, yaw, pitch), DebugFlyCamera(position, yaw, pitch)} { }

void DebugSplitScreen::Update() {
    const bool isApplicationFocused = IsApplicationFocused();
    const bool isControlDown = isApplicationFocused && IsKeyDown(VK_CONTROL);

    const bool isToggleChordDown = isControlDown && IsKeyDown('S');
    if (isToggleChordDown && !m_wasToggleChordDown)
        m_isSplit = !m_isSplit;
    m_wasToggleChordDown = isToggleChordDown;

    const bool isTabDown = isApplicationFocused && IsKeyDown(VK_TAB);
    if (isTabDown && !m_wasTabDown && m_isSplit)
        m_focusedCameraIndex = (m_focusedCameraIndex + 1u) % k_maxViewsCount;
    m_wasTabDown = isTabDown;

    // Ctrl suppresses camera input so the S of Ctrl+S doesn't move the camera backwards.
    for (uint32_t cameraIndex = 0u; cameraIndex < k_maxViewsCount; cameraIndex++)
        m_cameras[cameraIndex].Update(cameraIndex == m_focusedCameraIndex && !isControlDown);
}

uint32_t DebugSplitScreen::GetViewsCount() const {
    return m_isSplit ? k_maxViewsCount : 1u;
}

const DebugFlyCamera& DebugSplitScreen::GetViewCamera(uint32_t viewIndex) const {
    return m_cameras[GetCameraIndex(viewIndex)];
}

UInt32Rect DebugSplitScreen::GetViewRect(uint32_t viewIndex, uint32_t viewportWidth, uint32_t viewportHeight) const {
    if (!m_isSplit)
        return UInt32Rect{0u, 0u, viewportWidth, viewportHeight};

    const uint32_t splitX = viewportWidth / 2u;
    return viewIndex == 0u
        ? UInt32Rect{0u, 0u, splitX, viewportHeight}
        : UInt32Rect{splitX, 0u, viewportWidth, viewportHeight};
}

uint32_t DebugSplitScreen::GetCameraIndex(uint32_t viewIndex) const {
    // Single view shows whichever camera was last focused, so collapsing keeps the view you were driving.
    return m_isSplit ? viewIndex : m_focusedCameraIndex;
}
