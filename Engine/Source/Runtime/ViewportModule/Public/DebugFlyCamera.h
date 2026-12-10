#pragma once

#include <chrono>
#include <glm/glm.hpp>

class DebugFlyCamera {
public:
    DebugFlyCamera(const glm::vec3& position, float yaw, float pitch);

    void Update(bool hasInputFocus = true);

    [[nodiscard]] glm::mat4 GetWorldToViewMatrix() const;
    [[nodiscard]] const glm::vec3& GetPosition() const;

private:
    glm::vec3 m_position;
    float m_yaw;
    float m_pitch;

    float m_moveSpeed = 3.0f;
    float m_boostMultiplier = 4.0f;
    float m_lookSensitivity = 0.0025f;

    bool m_isLooking = false;
    long m_lastCursorX = 0;
    long m_lastCursorY = 0;
    std::chrono::steady_clock::time_point m_lastUpdateTime = std::chrono::steady_clock::now();

    [[nodiscard]] glm::vec3 GetForward() const;
};
