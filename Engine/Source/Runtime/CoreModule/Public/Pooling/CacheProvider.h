#pragma once

#include <concepts>
#include <type_traits>
#include <unordered_map>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Allocator.h"
#include "CacheDescriptor.h"

template<typename TCached, typename TDescriptor, RawAllocator TAllocator = DefaultAllocator, auto TAllocatorCreateInfo = DefaultAllocatorCreateInfo{}>
requires std::is_base_of_v<CacheDescriptor, TDescriptor>
    and std::equality_comparable<TDescriptor>
    and std::copy_constructible<TDescriptor>
class CacheProvider {
public:
    virtual ~CacheProvider() {
        for (auto& [descriptor, cached] : m_cache) {
            cached->~TCached();
        }
    }

    [[nodiscard]] TCached* GetOrCreate(const TDescriptor& desc) {
        auto cachedIterator = m_cache.find(desc);
        if (cachedIterator != m_cache.end())
            return cachedIterator->second;

        HostMemoryAllocation allocation = MemoryModule::AllocateMemory<TAllocator, TCached>(m_allocator, 1ull);
        if (!allocation.IsValid())
            return nullptr;

        InOutCreateParams<Photon::Result> inOutCreateParams{};
        inOutCreateParams.m_preAllocatedMemory = *allocation.m_memory;
        TCached* cached = CreateCached(desc, &inOutCreateParams);
        if (inOutCreateParams.m_result != Photon::Result::Success) {
            if (cached != nullptr)
                cached->~TCached();

            if constexpr (IndividualFreeingAllocator<TAllocator>)
                m_allocator.FreeMemory(allocation);

            return nullptr;
        }

        m_cache.emplace(desc, cached);
        return cached;
    }

protected:
    CacheProvider() : m_allocator(TAllocatorCreateInfo) { }

    virtual TCached* CreateCached(const TDescriptor& desc, InOutCreateParams<Photon::Result>* inOutCreateParams) = 0;

private:
    std::unordered_map<TDescriptor, TCached*, DescriptorHasher<TDescriptor>> m_cache;
    TAllocator m_allocator;
};
