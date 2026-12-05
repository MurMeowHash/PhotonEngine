#pragma once

#include <cstddef>
#include <functional>
#include <ranges>

class CacheHasher {
public:
    CacheHasher& FromHash(size_t hash) {
        m_seed = hash;
        return *this;
    }

    template<typename T>
    CacheHasher& Combine(const T& value) {
        m_seed ^= std::hash<T>{}(value) + 0x9e3779b9 + (m_seed << 6) + (m_seed >> 2);
        return *this;
    }

    template<std::ranges::sized_range TRange>
    CacheHasher& CombineRange(const TRange& range) {
        Combine(static_cast<size_t>(std::ranges::size(range)));
        for (const auto& element : range)
            Combine(element);
        return *this;
    }

    [[nodiscard]] size_t GetHash() const {
        return m_seed;
    }
private:
    size_t m_seed = 0;
};
