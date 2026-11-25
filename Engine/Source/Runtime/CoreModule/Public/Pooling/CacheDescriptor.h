#pragma once

#include <concepts>
#include <cstddef>
#include "CacheHasher.h"

class CacheDescriptor {
public:
    virtual ~CacheDescriptor() = default;
    [[nodiscard]] virtual size_t GetIdentifier() const = 0;
};

class CacheDescriptorImmutable : public CacheDescriptor {
public:
    [[nodiscard]] size_t GetIdentifier() const final {
        if (!m_isIdentifierGenerated) {
            CacheHasher hasher;
            GenerateIdentifier(hasher);
            m_identifier = hasher.GetHash();
            m_isIdentifierGenerated = true;
        }

        return m_identifier;
    }

    bool operator==(const CacheDescriptorImmutable&) const {
        return true;
    }
protected:
    virtual void GenerateIdentifier(CacheHasher& hasher) const = 0;
private:
    mutable size_t m_identifier{};
    mutable bool m_isIdentifierGenerated = false;
};

template<std::derived_from<CacheDescriptor> TDescriptor>
struct DescriptorHasher {
    size_t operator()(const TDescriptor& desc) const {
        return desc.GetIdentifier();
    }
};

template<typename TDescriptor>
concept ObjectDescriptor = std::derived_from<TDescriptor, CacheDescriptor>
    && std::equality_comparable<TDescriptor>
    && std::copy_constructible<TDescriptor>;
