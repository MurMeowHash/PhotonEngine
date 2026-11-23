#pragma once

#include <cstddef>
#include <memory>
#include "Memory.h"
#include "MemoryChunk.h"
#include "MemoryPage.h"

struct HostMemoryInitializeInfo {
    std::byte* m_baseHandle;
    size_t m_baseOffset;
    MemoryInitializeInfo<size_t> m_memInfo;
};

class HostMemory final : public Memory<size_t> {
public:
    HostMemory();
    explicit HostMemory(const HostMemoryInitializeInfo& initializeInfo);

    void Initialize(const HostMemoryInitializeInfo& initializeInfo);
    void InvalidateMemory() override;

    [[nodiscard]] bool IsValid() const;
    [[nodiscard]] std::byte* GetBaseHandle() const;
    [[nodiscard]] void* GetPointer() const;

    void* operator*() const {
        return GetPointer();
    }

private:
    std::byte* m_baseHandle = nullptr;
    size_t m_baseOffset{};
};

struct HostMemoryAllocation {
    HostMemory m_memory;
    bool m_isDedicated;

    [[nodiscard]] bool IsValid() const {
        return m_memory.IsValid();
    }

    void Invalidate() {
        m_memory.InvalidateMemory();
    }
};

struct HostMemoryPageCreateInfo {
    size_t m_pageSize;
};

class HostMemoryPage final : public MemoryPage<size_t, HostMemory> {
public:
    explicit HostMemoryPage(const HostMemoryPageCreateInfo& createInfo);
    ~HostMemoryPage() override;

    [[nodiscard]] bool OwnsMemory(const HostMemory& memory) const override;
    [[nodiscard]] std::byte* GetMemoryHandle() const;

protected:
    void InitializeMemoryObject(HostMemory& memoryObject, const MemoryInitializeInfo<size_t>& memInitializeInfo) override;

private:
    std::byte* m_memoryHandle = nullptr;
    size_t m_memoryOffset{};
};

struct HostPagesAllocatorCreateInfo {
    size_t m_pageSize;
    bool m_releaseEmptyPages;
};

class HostPagesAllocator final : public MemoryPagesAllocator<size_t, HostMemory, HostMemoryPage> {
public:
    explicit HostPagesAllocator(const HostPagesAllocatorCreateInfo& createInfo);

protected:
    [[nodiscard]] std::unique_ptr<HostMemoryPage> AllocatePage(size_t pageSize) override;
};

class HostPagesAllocatorSeparate final : public MemoryPagesAllocatorSeparate<size_t, HostMemory, HostMemoryPage> {
protected:
    [[nodiscard]] std::unique_ptr<HostMemoryPage> AllocatePage(size_t pageSize) override;
};

struct HostMemoryChunkCreateInfo {
    size_t m_chunkSize;
};

class HostMemoryChunk final : public MemoryChunk<size_t, HostMemory> {
public:
    explicit HostMemoryChunk(const HostMemoryChunkCreateInfo& createInfo);
    ~HostMemoryChunk() override;

protected:
    void InitializeMemoryObject(HostMemory& memoryObject, const MemoryInitializeInfo<size_t>& memInitializeInfo) override;

private:
    std::byte* m_memoryHandle = nullptr;
    size_t m_memoryOffset{};
};

struct HostChunksAllocatorCreateInfo {
    size_t m_chunkSize;
};

class HostChunksAllocator final : public MemoryChunkAllocator<HostMemoryChunk> {
public:
    explicit HostChunksAllocator(const HostChunksAllocatorCreateInfo& createInfo);

protected:
    [[nodiscard]] HostMemoryChunk* CreateChunk() override;

private:
    size_t m_chunkSize;
};

class HostChunksAllocatorSeparate final : public MemoryChunkExtractedAllocatorSeparate<HostMemoryChunk> {
public:
    ~HostChunksAllocatorSeparate() override;

    void Release();

protected:
    [[nodiscard]] HostMemoryChunk* CreateChunk(const Request& request) override;
    void OnChunkExtracted(HostMemoryChunk* chunk) override;

private:
    MemoryChunkStack<HostMemoryChunk> m_extractedChunks;

    void DeleteExtractedChunks();
};
