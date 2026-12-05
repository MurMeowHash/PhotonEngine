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
#include "ObjectFunc.h"

struct PoolLimits {
    size_t m_initialPoolSize = 0;
    size_t m_maxPoolSize = SIZE_MAX;

    [[nodiscard]] static constexpr PoolLimits Unlimited(size_t initialCount = 0) {
        return PoolLimits{initialCount, SIZE_MAX};
    }

    [[nodiscard]] static constexpr PoolLimits UpTo(uint32_t maxCount, uint32_t initialCount = 0) {
        return PoolLimits{initialCount, maxCount};
    }

    [[nodiscard]] static constexpr PoolLimits Fixed(uint32_t count) {
        return PoolLimits{count, count};
    }
};

struct PoolShrinkPolicy {
    uint64_t m_maxUnusedDeltaStamp;

    [[nodiscard]] static constexpr PoolShrinkPolicy WithDeltaStamp(uint64_t maxUnusedDeltaStamp) {
        return PoolShrinkPolicy(maxUnusedDeltaStamp);
    }

    [[nodiscard]] static constexpr PoolShrinkPolicy Never() {
        return PoolShrinkPolicy(UINT64_MAX);
    }
};

template<typename TObject>
struct PoolObject {
    TObject m_handle;
    HostMemoryAllocation m_boundAllocation;
};

template<typename TObject>
struct PoolEntry {
    PoolObject<TObject> m_object;
    uint64_t m_returnStamp;
};

template<typename TObject>
struct PoolAllocation {
    PoolObject<TObject> m_object;

    static PoolAllocation<TObject> Invalid() {
        return PoolAllocation<TObject>({nullptr, {}});
    }

    [[nodiscard]] bool IsValid() const {
        return m_object.m_handle != nullptr && m_object.m_boundAllocation.IsValid();
    }

    void Invalidate() {
        m_object.m_handle = nullptr;
        m_object.m_boundAllocation.Invalidate();
    }
};

template<typename TObject, RawAllocator TAllocator>
class PoolCore {
public:
    using ObjectType = TObject;
    using AllocatorType = TAllocator;

    virtual ~PoolCore() {
        DestroyFreeObjects();
    }

    PoolAllocation<TObject*> Pop() {
        WarmUp();

        if (m_freeEntries.empty()) {
            PoolAllocation<TObject*> poolAllocation = ExtendPool();
            if (!poolAllocation.IsValid())
                return poolAllocation;
        }

        PoolEntry<TObject*> freeEntry = m_freeEntries.back();
        m_freeEntries.pop_back();
        return PoolAllocation<TObject*>(freeEntry.m_object);
    }

    PoolAllocation<std::shared_ptr<TObject>> PopSafeShared() {
        PoolAllocation<TObject*> unsafeAllocation = this->Pop();
        if (!unsafeAllocation.IsValid())
            return PoolAllocation<std::shared_ptr<TObject>>::Invalid();

        std::shared_ptr<TObject> sharedHandle(unsafeAllocation.m_object.m_handle,
            [this, allocation = unsafeAllocation.m_object.m_boundAllocation](TObject* objectHandle) {
                PoolAllocation<TObject*> returnedAllocation{PoolObject<TObject*>{objectHandle, allocation}};
                this->Return(returnedAllocation);
            });

        return PoolAllocation<std::shared_ptr<TObject>>{
            PoolObject<std::shared_ptr<TObject>>{std::move(sharedHandle), unsafeAllocation.m_object.m_boundAllocation}};
    }

    void Return(PoolAllocation<TObject*>& poolAllocation) {
        if (!poolAllocation.IsValid())
            return;

        ResetObject(poolAllocation.m_object.m_handle);
        m_freeEntries.emplace_back(poolAllocation.m_object, m_currentStamp);
        poolAllocation.Invalidate();
    }

    void ReturnSafeShared(PoolAllocation<std::shared_ptr<TObject>>& poolAllocation) {
        if (!poolAllocation.IsValid())
            return;

        poolAllocation.m_object.m_handle.reset();
        poolAllocation.Invalidate();
    }

    void WarmUp() {
        if (m_isWarmedUp)
            return;

        while (m_poolSize < m_limits.m_initialPoolSize) {
            if (!ExtendPool().IsValid())
                break;
        }

        m_isWarmedUp = true;
    }

    virtual void Stamp() {
        ++m_currentStamp;
    }

protected:
    std::vector<PoolEntry<TObject*>> m_freeEntries;
    uint64_t m_currentStamp{};
    size_t m_poolSize{};

    explicit PoolCore(const PoolLimits& limits)
    : m_limits(limits) {}

    virtual TObject* CreateObject(InOutCreateParams<Photon::Result>* inOutCreateParams) = 0;
    virtual TAllocator& GetPoolAllocator() = 0;

    virtual void ResetObject(TObject* object) {}

    void DestroyFreeObjects() {
        for (PoolEntry<TObject*>& entry : m_freeEntries)
            entry.m_object.m_handle->~TObject();

        m_poolSize -= m_freeEntries.size();
        m_freeEntries.clear();
    }

private:
    PoolLimits m_limits{};
    bool m_isWarmedUp = false;

    PoolAllocation<TObject*> ExtendPool() {
        if (m_poolSize >= m_limits.m_maxPoolSize)
            return PoolAllocation<TObject*>::Invalid();

        TAllocator& poolAllocator = GetPoolAllocator();
        HostMemoryAllocation allocation = MemoryModule::AllocateMemory<TAllocator, TObject>(poolAllocator, 1ull);
        if (!allocation.IsValid())
            return PoolAllocation<TObject*>::Invalid();

        InOutCreateParams<Photon::Result> objectInOut{};
        objectInOut.m_result = Photon::Result::UnknownFailure;
        objectInOut.m_preAllocatedMemory = *allocation.m_memory;
        TObject* poolObject = CreateObject(&objectInOut);
        if (objectInOut.m_result != Photon::Result::Success || poolObject == nullptr) {
            if (poolObject != nullptr)
                poolObject->~TObject();

            if constexpr (IndividualFreeingAllocator<TAllocator>)
                poolAllocator.FreeMemory(allocation);

            return PoolAllocation<TObject*>::Invalid();
        }

        ++m_poolSize;
        PoolObject<TObject*> extendedObject = PoolObject<TObject*>(poolObject, allocation);
        m_freeEntries.emplace_back(extendedObject, m_currentStamp);
        return PoolAllocation<TObject*>(extendedObject);
    }
};

template<typename TObject, IndividualFreeingAllocator TAllocator = SystemAllocator>
class PoolShrinkableCore : public PoolCore<TObject, TAllocator> {
public:
    void Stamp() final override {
        PoolCore<TObject, TAllocator>::Stamp();
        if (this->m_freeEntries.empty())
            return;

        TAllocator& poolAllocator = this->GetPoolAllocator();
        size_t evictedCount = 0;
        while (evictedCount < this->m_freeEntries.size()) {
            PoolEntry<TObject*>& entry = this->m_freeEntries[evictedCount];
            const uint64_t entryDeltaStamp = this->m_currentStamp - entry.m_returnStamp;
            if (entryDeltaStamp <= m_shrinkPolicy.m_maxUnusedDeltaStamp)
                break;

            entry.m_object.m_handle->~TObject();
            poolAllocator.FreeMemory(entry.m_object.m_boundAllocation);
            ++evictedCount;
        }

        if (evictedCount == 0)
            return;

        this->m_freeEntries.erase(this->m_freeEntries.begin(), this->m_freeEntries.begin() + evictedCount);
        this->m_poolSize -= evictedCount;
    }

protected:
    PoolShrinkableCore(const PoolLimits& limits, const PoolShrinkPolicy& shrinkPolicy)
    : PoolCore<TObject, TAllocator>(limits), m_shrinkPolicy(shrinkPolicy) {}

private:
    PoolShrinkPolicy m_shrinkPolicy;
};

template<typename TObject, RawAllocator TAllocator = SystemAllocator, auto TAllocatorCreateInfo = SystemAllocatorCreateInfo()>
class Pool : public PoolCore<TObject, TAllocator> {
public:
    ~Pool() override {
        this->DestroyFreeObjects();
        m_poolAllocator.FreeAllMemory();
    }

protected:
    TAllocator& GetPoolAllocator() final override {
        return m_poolAllocator;
    }

protected:
    TAllocator m_poolAllocator;

    explicit Pool(const PoolLimits& limits)
    : PoolCore<TObject, TAllocator>(limits),
    m_poolAllocator(TAllocatorCreateInfo) {}

};

template<typename TObject, IndividualFreeingAllocator TAllocator = SystemAllocator, auto TAllocatorCreateInfo = SystemAllocatorCreateInfo()>
class PoolShrinkable : public PoolShrinkableCore<TObject, TAllocator> {
public:
    ~PoolShrinkable() override {
        this->DestroyFreeObjects();
        m_poolAllocator.FreeAllMemory();
    }

protected:
    TAllocator& GetPoolAllocator() final override {
        return m_poolAllocator;
    }

protected:
    TAllocator m_poolAllocator;

    PoolShrinkable(const PoolLimits& limits, const PoolShrinkPolicy& shrinkPolicy)
    : PoolShrinkableCore<TObject, TAllocator>(limits, shrinkPolicy),
    m_poolAllocator(TAllocatorCreateInfo) {}

};

template<typename TPoolCore>
concept PoolCoreType = std::derived_from<TPoolCore,
    PoolCore<typename TPoolCore::ObjectType, typename TPoolCore::AllocatorType>>;

template<ObjectDescriptor TDescriptor, PoolCoreType TPoolCore>
class CachePoolAdaptor final : public TPoolCore {
    using TObject = typename TPoolCore::ObjectType;
    using TAllocator = typename TPoolCore::AllocatorType;
    using TCreateFunc = IFunc<TObject*, const TDescriptor&, InOutCreateParams<Photon::Result>*>;

protected:
    TObject* CreateObject(InOutCreateParams<Photon::Result> *inOutCreateParams) override {
        return m_createObjectFunc(m_objectDescriptor, inOutCreateParams);
    }

    TAllocator& GetPoolAllocator() override {
        return m_allocator;
    }

public:
    template<typename... TCoreArgs>
    CachePoolAdaptor(
        TAllocator& allocator,
        const TDescriptor& objectDescriptor,
        const TCreateFunc& createObjectFunc,
        TCoreArgs&&... coreArgs)
    : TPoolCore(std::forward<TCoreArgs>(coreArgs)...),
    m_allocator(allocator),
    m_objectDescriptor(objectDescriptor),
    m_createObjectFunc(createObjectFunc)
    {}

private:
    TAllocator& m_allocator;
    TDescriptor m_objectDescriptor;
    const TCreateFunc& m_createObjectFunc;
};

template<typename TObject, ObjectDescriptor TDescriptor>
struct CachePoolAllocation : public PoolAllocation<TObject> {
    TDescriptor m_descriptor;

    static CachePoolAllocation Invalid(const TDescriptor& desc) {
        return CachePoolAllocation{PoolAllocation<TObject>::Invalid(), desc};
    }
};

template<typename TObject, ObjectDescriptor TDescriptor, RawAllocator TAllocator, PoolCoreType TPoolCore>
requires std::same_as<typename TPoolCore::ObjectType, TObject> && std::same_as<typename TPoolCore::AllocatorType, TAllocator>
class CachePoolCore {
    using TAdaptor = CachePoolAdaptor<TDescriptor, TPoolCore>;

public:
    virtual ~CachePoolCore() = default;

    CachePoolAllocation<TObject*, TDescriptor> Pop(const TDescriptor& desc) {
        auto freeObjectsPoolIterator = m_freeObjectPools.find(desc);
        if (freeObjectsPoolIterator == m_freeObjectPools.end())
            freeObjectsPoolIterator = EmplaceSubPool(desc);

        PoolAllocation<TObject*> adaptorPoolAllocation = freeObjectsPoolIterator->second.Pop();
        return CachePoolAllocation<TObject*, TDescriptor>{adaptorPoolAllocation, desc};
    }

    CachePoolAllocation<std::shared_ptr<TObject>, TDescriptor> PopSafeShared(const TDescriptor& desc) {
        CachePoolAllocation<TObject*, TDescriptor> unsafeAllocation = this->Pop(desc);
        if (!unsafeAllocation.IsValid())
            return CachePoolAllocation<std::shared_ptr<TObject>, TDescriptor>{PoolAllocation<std::shared_ptr<TObject>>::Invalid(), desc};

        std::shared_ptr<TObject> sharedHandle(unsafeAllocation.m_object.m_handle,
            [this, allocation = unsafeAllocation.m_object.m_boundAllocation, desc](TObject* objectHandle) {
                CachePoolAllocation<TObject*, TDescriptor> returnedAllocation{{PoolObject<TObject*>{objectHandle, allocation}}, desc};
                this->Return(returnedAllocation);
            });

        return CachePoolAllocation<std::shared_ptr<TObject>, TDescriptor>{
            {PoolObject<std::shared_ptr<TObject>>{std::move(sharedHandle), unsafeAllocation.m_object.m_boundAllocation}}, desc};
    }

    void Return(CachePoolAllocation<TObject*, TDescriptor>& poolAllocation) {
        if (!poolAllocation.IsValid())
            return;

        auto freeObjectsPoolIterator = m_freeObjectPools.find(poolAllocation.m_descriptor);
        assert(freeObjectsPoolIterator != m_freeObjectPools.end());
        if (freeObjectsPoolIterator == m_freeObjectPools.end())
            return;

        ResetObject(poolAllocation.m_object.m_handle);
        freeObjectsPoolIterator->second.Return(poolAllocation);
    }

    void ReturnSafeShared(CachePoolAllocation<std::shared_ptr<TObject>, TDescriptor>& poolAllocation) {
        if (!poolAllocation.IsValid())
            return;

        poolAllocation.m_object.m_handle.reset();
        poolAllocation.Invalidate();
    }

    void Stamp() {
        for (auto& [desc, subPool] : m_freeObjectPools)
            subPool.Stamp();
    }

protected:
    PoolLimits m_limits;

    virtual TAllocator& GetPoolAllocator() = 0;
    virtual TObject* CreateObject(const TDescriptor& desc, InOutCreateParams<Photon::Result>* inOutCreateParams) = 0;
    virtual void ResetObject(TObject* object) {}

    using SubPoolMap = std::unordered_map<TDescriptor, TAdaptor, DescriptorHasher<TDescriptor>>;
    using SubPoolIterator = typename SubPoolMap::iterator;

    explicit CachePoolCore(const PoolLimits& limits)
    : m_limits(limits) {}

    virtual SubPoolIterator EmplaceSubPool(const TDescriptor& desc) = 0;

    void DestroySubPools() {
        m_freeObjectPools.clear();
    }

    template<typename... TCoreArgs>
    SubPoolIterator ConstructSubPool(const TDescriptor& desc, TCoreArgs&&... coreArgs) {
        return m_freeObjectPools.try_emplace(desc, GetPoolAllocator(), desc, m_createObjectFunc, std::forward<TCoreArgs>(coreArgs)...).first;
    }

private:
    SubPoolMap m_freeObjectPools;

    ObjectFunc<CachePoolCore, TObject*, const TDescriptor&, InOutCreateParams<Photon::Result>*> m_createObjectFunc =
        ObjectFunc<CachePoolCore, TObject*, const TDescriptor&, InOutCreateParams<Photon::Result>*>(this, &CachePoolCore::CreateObject);
};

template<typename TObject, ObjectDescriptor TDescriptor, RawAllocator TAllocator = SystemAllocator, auto TAllocatorCreateInfo = SystemAllocatorCreateInfo()>
class CachePool : public CachePoolCore<TObject, TDescriptor, TAllocator, PoolCore<TObject, TAllocator>> {
private:
    using TCore = CachePoolCore<TObject, TDescriptor, TAllocator, PoolCore<TObject, TAllocator>>;

public:
    ~CachePool() override {
        this->DestroySubPools();
        m_poolAllocator.FreeAllMemory();
    }

protected:
    TAllocator& GetPoolAllocator() final override {
        return m_poolAllocator;
    }

    typename TCore::SubPoolIterator EmplaceSubPool(const TDescriptor& desc) final override {
        return this->ConstructSubPool(desc, this->m_limits);
    }

protected:
    explicit CachePool(const PoolLimits& limits)
    : TCore(limits),
    m_poolAllocator(TAllocatorCreateInfo) {}

private:
    TAllocator m_poolAllocator;
};

template<typename TObject, ObjectDescriptor TDescriptor, IndividualFreeingAllocator TAllocator = SystemAllocator, auto TAllocatorCreateInfo = SystemAllocatorCreateInfo()>
class CachePoolShrinkable : public CachePoolCore<TObject, TDescriptor, TAllocator, PoolShrinkableCore<TObject, TAllocator>> {
private:
    using TCore = CachePoolCore<TObject, TDescriptor, TAllocator, PoolShrinkableCore<TObject, TAllocator>>;

public:
    ~CachePoolShrinkable() override {
        this->DestroySubPools();
        m_poolAllocator.FreeAllMemory();
    }

protected:
    TAllocator& GetPoolAllocator() final override {
        return m_poolAllocator;
    }

    typename TCore::SubPoolIterator EmplaceSubPool(const TDescriptor& desc) final override {
        return this->ConstructSubPool(desc, this->m_limits, m_shrinkPolicy);
    }

protected:
    CachePoolShrinkable(const PoolLimits& limits, const PoolShrinkPolicy& shrinkPolicy)
    : TCore(limits),
    m_poolAllocator(TAllocatorCreateInfo),
    m_shrinkPolicy(shrinkPolicy) {}

private:
    TAllocator m_poolAllocator;
    PoolShrinkPolicy m_shrinkPolicy;
};
