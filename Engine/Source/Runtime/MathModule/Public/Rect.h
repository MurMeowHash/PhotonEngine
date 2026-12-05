#pragma once

#include <cstdint>

template<typename T>
struct Rect {
    T m_minX{};
    T m_minY{};
    T m_maxX{};
    T m_maxY{};

    [[nodiscard]] static constexpr Rect FromSize(T x, T y, T width, T height) {
        return Rect{x, y, x + width, y + height};
    }

    [[nodiscard]] constexpr T GetWidth() const {
        return m_maxX - m_minX;
    }

    [[nodiscard]] constexpr T GetHeight() const {
        return m_maxY - m_minY;
    }

    [[nodiscard]] constexpr bool IsEmpty() const {
        return m_maxX <= m_minX || m_maxY <= m_minY;
    }

    [[nodiscard]] constexpr bool operator==(const Rect&) const = default;
};

using UInt32Rect = Rect<uint32_t>;