#pragma once

#include <functional>
#include <string_view>
#include "Pooling/CacheDescriptor.h"

class WindowClassDescriptor : public CacheDescriptorImmutable {
public:
    const char* m_className;

    bool operator==(const WindowClassDescriptor& other) const {
        return std::string_view(m_className) == std::string_view(other.m_className);
    }
protected:
    void GenerateIdentifier(CacheHasher& hasher) const override {
        hasher.Combine(std::string_view(m_className));
    }
};
