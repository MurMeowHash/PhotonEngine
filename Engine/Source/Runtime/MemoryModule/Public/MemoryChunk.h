#pragma once

#include <concepts>
#include "Memory.h"
#include "MemoryOperationsCommon.h"

template<typename TRequest, typename TAllocation>
class MemoryChunkBase;

template<typename TChunk>
concept AllocatableMemoryChunk = std::derived_from<TChunk,
        MemoryChunkBase<typename TChunk::AllocationRequest, typename TChunk::Allocation>>
    && std::default_initializable<typename TChunk::Allocation>;

template<AllocatableMemoryChunk TChunk>
class MemoryChunkStack;

template<AllocatableMemoryChunk TChunk>
class MemoryChunkList;

template<typename TRequest, typename TAllocation>
class MemoryChunkBase {
public:
    using AllocationRequest = TRequest;
    using Allocation = TAllocation;

    virtual ~MemoryChunkBase() = default;

    [[nodiscard]] virtual bool TryAllocate(const TRequest& request, TAllocation& outAllocation) = 0;
    virtual void Reset() = 0;

private:
    MemoryChunkBase* m_next = nullptr;

    template<AllocatableMemoryChunk TChunk>
    friend class MemoryChunkStack;

    template<AllocatableMemoryChunk TChunk>
    friend class MemoryChunkList;
};

template<AllocatableMemoryChunk TChunk>
class MemoryChunkStack {
public:
    void Push(TChunk* chunk) {
        chunk->m_next = m_root;
        m_root = chunk;
    }

    TChunk* Pop() {
        if (m_root == nullptr)
            return nullptr;

        TChunk* chunk = m_root;
        m_root = static_cast<TChunk*>(chunk->m_next);
        chunk->m_next = nullptr;
        return chunk;
    }

    [[nodiscard]] bool IsEmpty() const {
        return m_root == nullptr;
    }

private:
    TChunk* m_root = nullptr;
};

template<AllocatableMemoryChunk TChunk>
class MemoryChunkList {
public:
    [[nodiscard]] bool IsEmpty() const {
        return m_root == nullptr;
    }

    [[nodiscard]] TChunk* GetCurrent() const {
        return m_current;
    }

    void Append(TChunk* chunk) {
        chunk->m_next = nullptr;
        if (m_last == nullptr) {
            m_root = chunk;
            m_current = chunk;
            m_last = chunk;
            return;
        }

        m_last->m_next = chunk;
        m_last = chunk;
    }

    TChunk* Advance() {
        if (m_current == nullptr || m_current->m_next == nullptr)
            return nullptr;

        m_current = static_cast<TChunk*>(m_current->m_next);
        return m_current;
    }

    void Rewind() {
        m_current = m_root;
    }

    template<typename TFunc>
    void ForEach(TFunc&& func) {
        TChunk* inspectedChunk = m_root;
        while (inspectedChunk != nullptr) {
            TChunk* nextChunk = static_cast<TChunk*>(inspectedChunk->m_next);
            func(inspectedChunk);
            inspectedChunk = nextChunk;
        }
    }

    void DeleteAll() {
        ForEach([](TChunk* chunk) {
            delete chunk;
        });

        m_root = nullptr;
        m_current = nullptr;
        m_last = nullptr;
    }

private:
    TChunk* m_root = nullptr;
    TChunk* m_current = nullptr;
    TChunk* m_last = nullptr;
};

template<typename TSize>
struct MemoryAllocationRequest {
    TSize m_size;
    TSize m_alignment;
};

template<typename TSize, std::derived_from<Memory<TSize>> TMemory>
class MemoryChunk : public MemoryChunkBase<MemoryAllocationRequest<TSize>, TMemory> {
public:
    [[nodiscard]] bool TryAllocate(const MemoryAllocationRequest<TSize>& request, TMemory& outAllocation) override {
        TSize alignedOffset = Photon::MemoryOperationsCommon::AlignForward(m_offset, request.m_alignment);
        if (request.m_size + alignedOffset > m_memory.GetOffset() + m_memory.GetSize())
            return false;

        MemoryInitializeInfo<TSize> memInitializeInfo{};
        memInitializeInfo.m_offset = alignedOffset;
        memInitializeInfo.m_alignmentOffset = alignedOffset - m_offset;
        memInitializeInfo.m_size = request.m_size;
        InitializeMemoryObject(outAllocation, memInitializeInfo);

        m_offset = alignedOffset + request.m_size;
        return true;
    }

    void Reset() override {
        m_offset = m_memory.GetOffset();
    }

protected:
    TMemory m_memory;

    virtual void InitializeMemoryObject(TMemory& memoryObject, const MemoryInitializeInfo<TSize>& memInitializeInfo) = 0;

private:
    TSize m_offset{};
};

template<AllocatableMemoryChunk TChunk>
class MemoryChunkExtractedAllocatorBase {
public:
    using Request = TChunk::AllocationRequest;
    using Allocation = TChunk::Allocation;

    virtual ~MemoryChunkExtractedAllocatorBase() = default;

    virtual void FreeAll() {
        delete m_current;
        m_current = nullptr;
    }

protected:
    TChunk* m_current = nullptr;

    virtual void OnChunkExtracted(TChunk* chunk) = 0;

    Allocation AllocateFromNewChunk(TChunk* chunk, const Request& request) {
        if (chunk == nullptr)
            return Allocation{};

        Allocation allocation{};
        if (!chunk->TryAllocate(request, allocation)) {
            delete chunk;
            return Allocation{};
        }

        if (m_current != nullptr)
            OnChunkExtracted(m_current);

        m_current = chunk;
        return allocation;
    }
};

template<AllocatableMemoryChunk TChunk>
class MemoryChunkExtractedAllocator : public MemoryChunkExtractedAllocatorBase<TChunk> {
public:
    using Request = TChunk::AllocationRequest;
    using Allocation = TChunk::Allocation;

    ~MemoryChunkExtractedAllocator() override {
        MemoryChunkExtractedAllocator::FreeAll();
    }

    void FreeAll() final override {
        MemoryChunkExtractedAllocatorBase<TChunk>::FreeAll();

        while (!m_freeChunks.IsEmpty())
            delete m_freeChunks.Pop();
    }

    Allocation Allocate(const Request& request) {
        Allocation allocation{};
        if (this->m_current != nullptr && this->m_current->TryAllocate(request, allocation))
            return allocation;

        TChunk* chunk = m_freeChunks.IsEmpty() ? CreateChunk() : m_freeChunks.Pop();
        return this->AllocateFromNewChunk(chunk, request);
    }

    void AddFreeChunk(TChunk* chunk) {
        m_freeChunks.Push(chunk);
    }

protected:
    virtual TChunk* CreateChunk() = 0;

private:
    MemoryChunkStack<TChunk> m_freeChunks;
};

template<AllocatableMemoryChunk TChunk, typename... TChunkArgs>
class MemoryChunkExtractedAllocatorSeparate : public MemoryChunkExtractedAllocatorBase<TChunk> {
public:
    using Request = TChunk::AllocationRequest;
    using Allocation = TChunk::Allocation;

    void FreeAll() final override {
        MemoryChunkExtractedAllocatorBase<TChunk>::FreeAll();
    }

    ~MemoryChunkExtractedAllocatorSeparate() override {
        MemoryChunkExtractedAllocatorSeparate::FreeAll();
    }

    Allocation Allocate(const Request& request, const TChunkArgs&... chunkArgs) {
        return this->AllocateFromNewChunk(CreateChunk(request, chunkArgs...), request);
    }

protected:
    virtual TChunk* CreateChunk(const Request& request, const TChunkArgs&... chunkArgs) = 0;
};

template<AllocatableMemoryChunk TChunk>
class MemoryChunkAllocator {
public:
    using Request = TChunk::AllocationRequest;
    using Allocation = TChunk::Allocation;

    virtual ~MemoryChunkAllocator() {
        FreeAll();
    }

    void FreeAll() {
        m_chunkList.DeleteAll();
    }

    Allocation Allocate(const Request& request) {
        if (m_chunkList.IsEmpty() && !AppendNewChunk())
            return Allocation{};

        Allocation allocation{};
        if (m_chunkList.GetCurrent()->TryAllocate(request, allocation))
            return allocation;

        if (m_chunkList.Advance() == nullptr) {
            if (!AppendNewChunk())
                return Allocation{};

            m_chunkList.Advance();
        }

        m_chunkList.GetCurrent()->TryAllocate(request, allocation);
        return allocation;
    }

    void Invalidate() {
        m_chunkList.ForEach([](TChunk* chunk) {
            chunk->Reset();
        });

        m_chunkList.Rewind();
    }

protected:
    virtual TChunk* CreateChunk() = 0;

private:
    MemoryChunkList<TChunk> m_chunkList;

    bool AppendNewChunk() {
        TChunk* chunk = CreateChunk();
        if (chunk == nullptr)
            return false;

        m_chunkList.Append(chunk);
        return true;
    }
};