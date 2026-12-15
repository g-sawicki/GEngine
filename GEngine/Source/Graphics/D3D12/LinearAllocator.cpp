#include "PCH.hpp"

#include "LinearAllocator.hpp"

#include "Core/Utility/Math.hpp"

namespace GEngine {

LinearAllocator::LinearAllocator(Device& device, size_t size) : m_Size(size) {
    const BufferDesc desc{.Size = size, .HeapType = D3D12_HEAP_TYPE_UPLOAD};
    m_Buffer = std::make_unique<Buffer>(device, desc);
    m_Head = m_Buffer->Map();
    m_GpuHead = m_Buffer->GetGPUVirtualAddress();
}

LinearAllocator::~LinearAllocator() {
    m_Buffer->Unmap();
}

void LinearAllocator::Reset() {
    m_Index = 0;
}

LinearAllocation LinearAllocator::Allocate(size_t size, size_t alignment) {
    const size_t offset = RoundUp(m_Index, alignment);
    if (offset + size > m_Size)
        throw std::out_of_range("LinearAllocator exhausted.");
    m_Index = offset + size;
    return {
        .CpuAddress = static_cast<uint8_t*>(m_Head) + offset,
        .GpuAddress = m_GpuHead + offset,
        .Offset = offset,
    };
}

} // namespace GEngine
