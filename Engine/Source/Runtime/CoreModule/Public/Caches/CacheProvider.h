#pragma once

#include <concepts>
#include <unordered_map>
#include "CacheDescriptor.h"
#include "IAllocator.h"
#include "SimpleAllocator.h"

template<typename TCached, typename TDescriptor>
requires std::is_base_of_v<CacheDescriptor, TDescriptor>
    and std::equality_comparable<TDescriptor>
    and std::copy_constructible<TDescriptor>
class CacheProvider {
public:
    virtual ~CacheProvider(){
        for (auto& [descriptor, cached] : m_cache)
            cached->~TCached();

        if (m_isNativeAllocator) {
            m_allocator->FreeMemory();
            delete m_allocator;
        }
    }

    TCached* Pool(const TDescriptor& desc) {
        auto cachedIterator = m_cache.find(desc);
        TCached* candidate = nullptr;
        if (cachedIterator != m_cache.end()) {
            candidate = cachedIterator->second;
        } else {
            void* cachedMemory = m_allocator->AllocateMemory(sizeof(TCached));
            TCached* cached = CreateCached(desc, cachedMemory);
            m_cache.emplace(desc, cached);
            candidate = cached;
        }

        return candidate;
    }
protected:
    CacheProvider(IAllocator* allocator = nullptr) {
        if (allocator == nullptr) {
            allocator = new SimpleAllocator(0);
            m_isNativeAllocator = true;
        }

        m_allocator = allocator;
    }

    virtual TCached* CreateCached(const TDescriptor& desc, void* allocatedMemory) = 0;
private:
    struct DescriptorHasher {
        size_t operator()(const TDescriptor& desc) const {
            return desc.GetIdentifier();
        }
    };

    std::unordered_map<TDescriptor, TCached*, DescriptorHasher> m_cache;
    IAllocator* m_allocator;
    bool m_isNativeAllocator = false;
};
