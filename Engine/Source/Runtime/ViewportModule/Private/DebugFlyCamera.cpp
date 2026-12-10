#include "../Public/DebugFlyCamera.h"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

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

    POINT WrapCursorInMonitor(POINT cursor) {
        MONITORINFO monitorInfo{};
        monitorInfo.cbSize = sizeof(MONITORINFO);
        if (!GetMonitorInfo(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST), &monitorInfo))
            return cursor;

        const RECT& bounds = monitorInfo.rcMonitor;
        constexpr long k_edgeMargin = 2;
        POINT wrapped = cursor;
        if (cursor.x <= bounds.left)
            wrapped.x = bounds.right - k_edgeMargin;
        else if (cursor.x >= bounds.right - 1)
            wrapped.x = bounds.left + k_edgeMargin;

        if (cursor.y <= bounds.top)
            wrapped.y = bounds.bottom - k_edgeMargin;
        else if (cursor.y >= bounds.bottom - 1)
            wrapped.y = bounds.top + k_edgeMargin;

        if (wrapped.x != cursor.x || wrapped.y != cursor.y)
            SetCursorPos(wrapped.x, wrapped.y);

        return wrapped;
    }
}

DebugFlyCamera::DebugFlyCamera(const glm::vec3& position, float yaw, float pitch)
: m_position(position), m_yaw(yaw), m_pitch(pitch) { }

void DebugFlyCamera::Update(bool hasInputFocus) {
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const float deltaTime = std::min(std::chrono::duration<float>(now - m_lastUpdateTime).count(), 0.1f);
    m_lastUpdateTime = now;

    if (!hasInputFocus || !IsApplicationFocused()) {
        m_isLooking = false;
        return;
    }

    POINT cursor{};
    GetCursorPos(&cursor);
    if (IsKeyDown(VK_RBUTTON)) {
        if (m_isLooking) {
            m_yaw -= static_cast<float>(cursor.x - m_lastCursorX) * m_lookSensitivity;
            m_pitch -= static_cast<float>(cursor.y - m_lastCursorY) * m_lookSensitivity;
            m_pitch = std::clamp(m_pitch, glm::radians(-89.0f), glm::radians(89.0f));
        }

        cursor = WrapCursorInMonitor(cursor);
        m_isLooking = true;
        m_lastCursorX = cursor.x;
        m_lastCursorY = cursor.y;
    }
    else {
        m_isLooking = false;
    }

    constexpr float k_keyTurnSpeed = 1.5f;
    if (IsKeyDown(VK_LEFT)) m_yaw += k_keyTurnSpeed * deltaTime;
    if (IsKeyDown(VK_RIGHT)) m_yaw -= k_keyTurnSpeed * deltaTime;
    if (IsKeyDown(VK_UP)) m_pitch += k_keyTurnSpeed * deltaTime;
    if (IsKeyDown(VK_DOWN)) m_pitch -= k_keyTurnSpeed * deltaTime;
    m_pitch = std::clamp(m_pitch, glm::radians(-89.0f), glm::radians(89.0f));

    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    const glm::vec3 forward = GetForward();
    const glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));

    glm::vec3 moveDirection(0.0f);
    if (IsKeyDown('W')) moveDirection += forward;
    if (IsKeyDown('S')) moveDirection -= forward;
    if (IsKeyDown('D')) moveDirection += right;
    if (IsKeyDown('A')) moveDirection -= right;
    if (IsKeyDown('E')) moveDirection += worldUp;
    if (IsKeyDown('Q')) moveDirection -= worldUp;

    if (glm::dot(moveDirection, moveDirection) > 0.0f) {
        const float speed = m_moveSpeed * (IsKeyDown(VK_SHIFT) ? m_boostMultiplier : 1.0f);
        m_position += glm::normalize(moveDirection) * speed * deltaTime;
    }
}

glm::mat4 DebugFlyCamera::GetWorldToViewMatrix() const {
    return glm::lookAt(m_position, m_position + GetForward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

const glm::vec3& DebugFlyCamera::GetPosition() const {
    return m_position;
}

glm::vec3 DebugFlyCamera::GetForward() const {
    return glm::vec3(
        glm::cos(m_pitch) * glm::sin(m_yaw),
        glm::sin(m_pitch),
        glm::cos(m_pitch) * glm::cos(m_yaw));
}
