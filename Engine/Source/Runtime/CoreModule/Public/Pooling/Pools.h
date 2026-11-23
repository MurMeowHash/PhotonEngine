#pragma once

#include <cassert>
#include <concepts>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#include "CoreGlobals.h"
#include "FactoryGlobals.h"
#include "Allocator.h"
#include "CacheDescriptor.h"

// All pools live here:
// - BulkPool:       never shrinks. For small pools of objects that are reused constantly (allocators, semaphores).
// - ShrinkablePool: Tick() destroys objects that stayed unused for too long.
// - SafeBulkPool:   BulkPool that hands out shared_ptrs which return the object when released.
// - CachePool:      one shrinkable sub-pool per descriptor (render targets and other described resources).
//
// Subclasses implement CreateObject (construct in inOutCreateParams->m_preAllocatedMemory, e.g. with
// Photon::AllocateObject, and push a result) and optionally ResetObject, which runs when an object is returned.
// Pools are not thread-safe.

struct PoolLimits {
    // Objects created up front on the first PopObject (or Prewarm). For a CachePool: per descriptor.
    uint32_t m_initialCount = 0;
    // The pool never holds more live objects than this. For a CachePool: per descriptor.
    uint32_t m_maxCount = UINT32_MAX;

    [[nodiscard]] static constexpr PoolLimits Unlimited(uint32_t initialCount = 0) {
        return PoolLimits{initialCount, UINT32_MAX};
    }

    [[nodiscard]] static constexpr PoolLimits UpTo(uint32_t maxCount, uint32_t initialCount = 0) {
        return PoolLimits{initialCount, maxCount};
    }

    [[nodiscard]] static constexpr PoolLimits Fixed(uint32_t count) {
        return PoolLimits{count, count};
    }
};

struct ShrinkPolicy {
    // An object returned more than this many Tick() calls ago is destroyed on the next Tick().
    uint32_t m_maxUnusedTicks = 60;
    // Never shrink below this many live objects. For a CachePool: per descriptor.
    uint32_t m_minRetained = 0;

    [[nodiscard]] static constexpr ShrinkPolicy AfterTicks(uint32_t maxUnusedTicks, uint32_t minRetained = 0) {
        return ShrinkPolicy{maxUnusedTicks, minRetained};
    }

    [[nodiscard]] static constexpr ShrinkPolicy Never() {
        return ShrinkPolicy{UINT32_MAX, 0};
    }
};

// Allocator tag for objects that allocate their own memory: CreateObject gets no pre-allocated memory and objects are
// destroyed with delete. Use it when an object's destruction has to be deferred (GPU resources handed to a deletion
// queue), since then the pool can't reuse the object's memory right away.
struct SelfAllocated {};

template<typename TAllocator>
concept PoolAllocator = RawAllocator<TAllocator> || std::same_as<TAllocator, SelfAllocated>;

template<typename TAllocator>
concept ShrinkablePoolAllocator = FreeingAllocator<TAllocator> || std::same_as<TAllocator, SelfAllocated>;

namespace Photon::Pooling {
    template<typename T>
    struct PoolEntry {
        T* m_object;
        uint64_t m_returnedAtTick;
    };

    // Owns the allocator and creates/destroys pooled objects with it.
    template<typename T, PoolAllocator TAllocator>
    class PoolStorage {
    public:
        static constexpr size_t k_defaultObjectsPerBlock = 16;
        static constexpr bool k_isSelfAllocated = std::same_as<TAllocator, SelfAllocated>;

        PoolStorage()
        : m_allocator(CreateDefaultAllocator()) { }

        template<typename TFirstArg, typename... TAllocatorArgs>
        explicit PoolStorage(TFirstArg&& firstArg, TAllocatorArgs&&... allocatorArgs)
        : m_allocator(std::forward<TFirstArg>(firstArg), std::forward<TAllocatorArgs>(allocatorArgs)...) { }

        template<typename TCreateFunc>
        [[nodiscard]] T* Create(TCreateFunc&& createFunc, Photon::Result& result) {
            void* memory = nullptr;
            if constexpr (!k_isSelfAllocated) {
                memory = m_allocator.Allocate(sizeof(T), alignof(T));
                if (memory == nullptr) {
                    result = Photon::Result::UnknownFailure;
                    return nullptr;
                }
            }

            InOutCreateParams<Photon::Result> inOutCreateParams{};
            inOutCreateParams.m_result = Photon::Result::UnknownFailure;
            inOutCreateParams.m_preAllocatedMemory = memory;
            T* object = createFunc(&inOutCreateParams);

            if (inOutCreateParams.m_result != Photon::Result::Success || object == nullptr) {
                if (object != nullptr)
                    Destroy(object);
                else
                    ReleaseMemory(memory);

                result = Photon::Result::UnknownFailure;
                return nullptr;
            }

            assert((k_isSelfAllocated || object == memory) && "CreateObject must construct in m_preAllocatedMemory");
            result = Photon::Result::Success;
            return object;
        }

        void Destroy(T* object) {
            if constexpr (k_isSelfAllocated) {
                delete object;
            } else {
                object->~T();
                ReleaseMemory(object);
            }
        }

    private:
        TAllocator m_allocator;

        void ReleaseMemory(void* memory) {
            if constexpr (FreeingAllocator<TAllocator>) {
                if (memory != nullptr)
                    m_allocator.Free(memory, sizeof(T));
            }
        }

        static TAllocator CreateDefaultAllocator() {
            if constexpr (std::same_as<TAllocator, LinearAllocator>)
                return LinearAllocator::ForObjects<T>(k_defaultObjectsPerBlock);
            else
                return TAllocator();
        }
    };

    // Free lists are used as stacks (push on return, pop on reuse), so they stay sorted by return time with the
    // oldest entries at the front. Eviction scans from the front and stops at the first entry that is still fresh.
    template<typename T, typename TDestroyFunc>
    uint32_t EvictStaleEntries(std::vector<PoolEntry<T>>& freeEntries, uint64_t currentTick, const ShrinkPolicy& shrinkPolicy,
        uint32_t liveCount, TDestroyFunc&& destroyFunc) {
        uint32_t evictedCount = 0;
        while (evictedCount < freeEntries.size()
            && liveCount - evictedCount > shrinkPolicy.m_minRetained
            && currentTick - freeEntries[evictedCount].m_returnedAtTick > shrinkPolicy.m_maxUnusedTicks) {
            destroyFunc(freeEntries[evictedCount].m_object);
            ++evictedCount;
        }

        freeEntries.erase(freeEntries.begin(), freeEntries.begin() + evictedCount);
        return evictedCount;
    }
}

template<typename T, PoolAllocator TAllocator>
class PoolCore {
public:
    virtual ~PoolCore() {
        assert(m_freeEntries.size() == m_liveCount && "Pool destroyed while some of its objects are still in use");
        for (const Photon::Pooling::PoolEntry<T>& entry : m_freeEntries)
            m_storage.Destroy(entry.m_object);
    }

    PoolCore(const PoolCore&) = delete;
    PoolCore& operator=(const PoolCore&) = delete;

    [[nodiscard]] T* PopObject(Photon::Result& result) {
        if (!m_isPrewarmed)
            Prewarm();

        if (m_freeEntries.empty())
            return TryCreateObject(result);

        T* object = m_freeEntries.back().m_object;
        m_freeEntries.pop_back();
        result = Photon::Result::Success;
        return object;
    }

    void ReturnObject(T* object) {
        if (object == nullptr)
            return;

        ResetObject(object);
        m_freeEntries.push_back({object, m_currentTick});
    }

    // Creates PoolLimits::m_initialCount objects now instead of on the first PopObject.
    void Prewarm() {
        m_isPrewarmed = true;
        while (m_liveCount < m_limits.m_initialCount) {
            Photon::Result createResult;
            T* object = TryCreateObject(createResult);
            if (object == nullptr)
                break;

            m_freeEntries.push_back({object, m_currentTick});
        }
    }

    [[nodiscard]] uint32_t GetLiveCount() const {
        return m_liveCount;
    }

    [[nodiscard]] uint32_t GetFreeCount() const {
        return static_cast<uint32_t>(m_freeEntries.size());
    }

protected:
    Photon::Pooling::PoolStorage<T, TAllocator> m_storage;
    std::vector<Photon::Pooling::PoolEntry<T>> m_freeEntries;
    uint64_t m_currentTick = 0;
    uint32_t m_liveCount = 0;

    template<typename... TAllocatorArgs>
    explicit PoolCore(const PoolLimits& limits, TAllocatorArgs&&... allocatorArgs)
    : m_storage(std::forward<TAllocatorArgs>(allocatorArgs)...), m_limits(limits) { }

    virtual T* CreateObject(InOutCreateParams<Photon::Result>* inOutCreateParams) = 0;
    virtual void ResetObject([[maybe_unused]] T* object) { }

private:
    PoolLimits m_limits;
    bool m_isPrewarmed = false;

    [[nodiscard]] T* TryCreateObject(Photon::Result& result) {
        if (m_liveCount >= m_limits.m_maxCount) {
            result = Photon::Result::UnknownFailure;
            return nullptr;
        }

        T* object = m_storage.Create([this](InOutCreateParams<Photon::Result>* inOutCreateParams) {
            return CreateObject(inOutCreateParams);
        }, result);

        if (object != nullptr)
            ++m_liveCount;

        return object;
    }
};

template<typename T, PoolAllocator TAllocator = LinearAllocator>
class BulkPool : public PoolCore<T, TAllocator> {
protected:
    template<typename... TAllocatorArgs>
    explicit BulkPool(const PoolLimits& limits, TAllocatorArgs&&... allocatorArgs)
    : PoolCore<T, TAllocator>(limits, std::forward<TAllocatorArgs>(allocatorArgs)...) { }
};

template<typename T, ShrinkablePoolAllocator TAllocator = PageAllocator>
class ShrinkablePool : public PoolCore<T, TAllocator> {
public:
    // Call once per frame (or whatever period the shrink policy is expressed in).
    void Tick() {
        ++this->m_currentTick;
        const uint32_t evictedCount = Photon::Pooling::EvictStaleEntries(this->m_freeEntries, this->m_currentTick, m_shrinkPolicy,
            this->m_liveCount, [this](T* object) { DestroyObject(object); });

        this->m_liveCount -= evictedCount;
    }

protected:
    template<typename... TAllocatorArgs>
    ShrinkablePool(const PoolLimits& limits, const ShrinkPolicy& shrinkPolicy, TAllocatorArgs&&... allocatorArgs)
    : PoolCore<T, TAllocator>(limits, std::forward<TAllocatorArgs>(allocatorArgs)...), m_shrinkPolicy(shrinkPolicy) { }

    // Runs when Tick() evicts an object. An override that defers destruction takes ownership of the object, which is
    // only valid with SelfAllocated. Destroying the pool itself always destroys objects immediately.
    virtual void DestroyObject(T* object) {
        this->m_storage.Destroy(object);
    }

private:
    ShrinkPolicy m_shrinkPolicy;
};

template<typename T, PoolAllocator TAllocator = LinearAllocator>
class SafeBulkPool : protected BulkPool<T, TAllocator> {
public:
    // The returned pointer gives the object back to the pool when its last copy is released, so it must not outlive
    // the pool (destroying the pool with objects still out asserts).
    [[nodiscard]] std::shared_ptr<T> PopObjectSafe(Photon::Result& result) {
        T* object = this->PopObject(result);
        if (object == nullptr)
            return nullptr;

        return std::shared_ptr<T>(object, [this](T* returnedObject) { this->ReturnObject(returnedObject); });
    }

    void ReturnObjectSafe(std::shared_ptr<T>& object) {
        object.reset();
    }

protected:
    template<typename... TAllocatorArgs>
    explicit SafeBulkPool(const PoolLimits& limits, TAllocatorArgs&&... allocatorArgs)
    : BulkPool<T, TAllocator>(limits, std::forward<TAllocatorArgs>(allocatorArgs)...) { }
};

template<typename T, typename TDescriptor, ShrinkablePoolAllocator TAllocator = PageAllocator>
requires std::is_base_of_v<CacheDescriptor, TDescriptor>
    and std::equality_comparable<TDescriptor>
    and std::copy_constructible<TDescriptor>
class CachePool {
public:
    virtual ~CachePool() {
        size_t freeCount = 0;
        for (auto& [descriptor, subPool] : m_subPools) {
            freeCount += subPool.m_freeEntries.size();
            for (const Photon::Pooling::PoolEntry<T>& entry : subPool.m_freeEntries)
                m_storage.Destroy(entry.m_object);
        }

        assert(freeCount == m_owners.size() && "CachePool destroyed while some of its objects are still in use");
    }

    CachePool(const CachePool&) = delete;
    CachePool& operator=(const CachePool&) = delete;

    [[nodiscard]] T* PopObject(const TDescriptor& descriptor, Photon::Result& result) {
        auto [subPoolIterator, isNewSubPool] = m_subPools.try_emplace(descriptor);
        SubPool& subPool = subPoolIterator->second;
        if (isNewSubPool)
            Prewarm(descriptor, subPool);

        if (subPool.m_freeEntries.empty())
            return TryCreateObject(descriptor, subPool, result);

        T* object = subPool.m_freeEntries.back().m_object;
        subPool.m_freeEntries.pop_back();
        result = Photon::Result::Success;
        return object;
    }

    void ReturnObject(T* object) {
        if (object == nullptr)
            return;

        auto ownerIterator = m_owners.find(object);
        assert(ownerIterator != m_owners.end() && "Object doesn't belong to this CachePool");
        if (ownerIterator == m_owners.end())
            return;

        ResetObject(object);
        ownerIterator->second->m_freeEntries.push_back({object, m_currentTick});
    }

    // Call once per frame. Destroys stale objects and drops descriptors that have no objects left.
    void Tick() {
        ++m_currentTick;
        for (auto subPoolIterator = m_subPools.begin(); subPoolIterator != m_subPools.end();) {
            SubPool& subPool = subPoolIterator->second;
            const uint32_t evictedCount = Photon::Pooling::EvictStaleEntries(subPool.m_freeEntries, m_currentTick, m_shrinkPolicy,
                subPool.m_liveCount, [this](T* object) {
                    m_owners.erase(object);
                    DestroyObject(object);
                });

            subPool.m_liveCount -= evictedCount;
            if (subPool.m_liveCount == 0)
                subPoolIterator = m_subPools.erase(subPoolIterator);
            else
                ++subPoolIterator;
        }
    }

protected:
    template<typename... TAllocatorArgs>
    CachePool(const PoolLimits& perDescriptorLimits, const ShrinkPolicy& shrinkPolicy, TAllocatorArgs&&... allocatorArgs)
    : m_storage(std::forward<TAllocatorArgs>(allocatorArgs)...), m_limits(perDescriptorLimits), m_shrinkPolicy(shrinkPolicy) { }

    virtual T* CreateObject(const TDescriptor& descriptor, InOutCreateParams<Photon::Result>* inOutCreateParams) = 0;
    virtual void ResetObject([[maybe_unused]] T* object) { }

    // Runs when Tick() evicts an object. See ShrinkablePool::DestroyObject.
    virtual void DestroyObject(T* object) {
        m_storage.Destroy(object);
    }

private:
    struct SubPool {
        std::vector<Photon::Pooling::PoolEntry<T>> m_freeEntries;
        uint32_t m_liveCount = 0;
    };

    Photon::Pooling::PoolStorage<T, TAllocator> m_storage;
    // unordered_map nodes never move, so the SubPool pointers stay valid until their sub-pool is erased.
    std::unordered_map<TDescriptor, SubPool, DescriptorHasher<TDescriptor>> m_subPools;
    std::unordered_map<T*, SubPool*> m_owners;
    PoolLimits m_limits;
    ShrinkPolicy m_shrinkPolicy;
    uint64_t m_currentTick = 0;

    void Prewarm(const TDescriptor& descriptor, SubPool& subPool) {
        while (subPool.m_liveCount < m_limits.m_initialCount) {
            Photon::Result createResult;
            T* object = TryCreateObject(descriptor, subPool, createResult);
            if (object == nullptr)
                break;

            subPool.m_freeEntries.push_back({object, m_currentTick});
        }
    }

    [[nodiscard]] T* TryCreateObject(const TDescriptor& descriptor, SubPool& subPool, Photon::Result& result) {
        if (subPool.m_liveCount >= m_limits.m_maxCount) {
            result = Photon::Result::UnknownFailure;
            return nullptr;
        }

        T* object = m_storage.Create([this, &descriptor](InOutCreateParams<Photon::Result>* inOutCreateParams) {
            return CreateObject(descriptor, inOutCreateParams);
        }, result);

        if (object == nullptr)
            return nullptr;

        ++subPool.m_liveCount;
        m_owners.emplace(object, &subPool);
        return object;
    }
};
