#include "../Public/HostMemory.h"
#include "MemoryOperationsCommon.h"

HostMemory::HostMemory() {
    InvalidateMemory();
}

HostMemory::HostMemory(const HostMemoryInitializeInfo& initializeInfo) {
    Initialize(initializeInfo);
}

void HostMemory::Initialize(const HostMemoryInitializeInfo& initializeInfo) {
    m_memoryHandle = initializeInfo.m_memoryHandle;
    InitializeMemory(initializeInfo.m_memInfo);
}

void HostMemory::InvalidateMemory() {
    m_memoryHandle = nullptr;
    InitializeMemory({0, 0, 0});
}

bool HostMemory::IsValid() const {
    return m_memoryHandle != nullptr;
}

std::byte* HostMemory::GetMemoryHandle() const {
    return m_memoryHandle;
}

HostMemoryPage::HostMemoryPage(const HostMemoryPageCreateInfo& createInfo) {
    m_memoryHandle = static_cast<std::byte*>(std::malloc(createInfo.m_pageSize));
    const size_t pageSize = m_memoryHandle != nullptr ? createInfo.m_pageSize : 0;
    m_memory.Initialize({m_memoryHandle, {pageSize, reinterpret_cast<uintptr_t>(m_memoryHandle), 0}});
    InvalidateMemory();
}

HostMemoryPage::~HostMemoryPage() {
    std::free(m_memoryHandle);
}

bool HostMemoryPage::OwnsMemory(const HostMemory& memory) const {
    return m_memoryHandle != nullptr && memory.GetMemoryHandle() == m_memoryHandle;
}

std::byte* HostMemoryPage::GetMemoryHandle() const {
    return m_memoryHandle;
}

void HostMemoryPage::InitializeMemoryObject(HostMemory& memoryObject, const MemoryInitializeInfo<size_t>& memInitializeInfo) {
    memoryObject.Initialize({m_memoryHandle, memInitializeInfo});
}

HostPagesAllocator::HostPagesAllocator(const HostPagesAllocatorCreateInfo& createInfo)
: MemoryPagesAllocator(createInfo.m_pageSize, createInfo.m_releaseEmptyPages) { }

std::unique_ptr<HostMemoryPage> HostPagesAllocator::AllocatePage(size_t pageSize) {
    return std::make_unique<HostMemoryPage>(HostMemoryPageCreateInfo{pageSize});
}

std::unique_ptr<HostMemoryPage> HostPagesAllocatorSeparate::AllocatePage(size_t pageSize) {
    return std::make_unique<HostMemoryPage>(HostMemoryPageCreateInfo{pageSize});
}

HostMemoryChunk::HostMemoryChunk(const HostMemoryChunkCreateInfo& createInfo) {
    m_memoryHandle = static_cast<std::byte*>(std::malloc(createInfo.m_chunkSize));
    const size_t chunkSize = m_memoryHandle != nullptr ? createInfo.m_chunkSize : 0;
    m_memory.Initialize({m_memoryHandle, {chunkSize, reinterpret_cast<uintptr_t>(m_memoryHandle), 0}});
    HostMemoryChunk::Reset();
}

HostMemoryChunk::~HostMemoryChunk() {
    std::free(m_memoryHandle);
}

void HostMemoryChunk::InitializeMemoryObject(HostMemory& memoryObject, const MemoryInitializeInfo<size_t>& memInitializeInfo) {
    memoryObject.Initialize({m_memoryHandle, memInitializeInfo});
}

HostChunksAllocator::HostChunksAllocator(const HostChunksAllocatorCreateInfo& createInfo)
: m_chunkSize(createInfo.m_chunkSize) { }

HostMemoryChunk* HostChunksAllocator::CreateChunk() {
    return new HostMemoryChunk({m_chunkSize});
}

HostChunksAllocatorSeparate::~HostChunksAllocatorSeparate() {
    DeleteExtractedChunks();
}

void HostChunksAllocatorSeparate::Release() {
    FreeAll();
    DeleteExtractedChunks();
}

HostMemoryChunk* HostChunksAllocatorSeparate::CreateChunk(const Request& request) {
    return new HostMemoryChunk({request.m_size});
}

void HostChunksAllocatorSeparate::OnChunkExtracted(HostMemoryChunk* chunk) {
    m_extractedChunks.Push(chunk);
}

void HostChunksAllocatorSeparate::DeleteExtractedChunks() {
    while (!m_extractedChunks.IsEmpty())
        delete m_extractedChunks.Pop();
}
