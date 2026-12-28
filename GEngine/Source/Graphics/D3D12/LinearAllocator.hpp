#pragma once

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/Device.hpp"

namespace GEngine {

struct LinearAllocation {
    void* CpuAddress{};
    D3D12_GPU_VIRTUAL_ADDRESS GpuAddress{};
    size_t Offset{};
};

class LinearAllocator {
  public:
    LinearAllocator(Device& device, size_t size);
    ~LinearAllocator();

    GE_NO_COPY_NO_MOVE(LinearAllocator)

    void Reset();

    [[nodiscard]] LinearAllocation Allocate(size_t size, size_t alignment);

    [[nodiscard]] Buffer& GetBuffer() noexcept { return m_Buffer; }
    [[nodiscard]] const Buffer& GetBuffer() const noexcept { return m_Buffer; }

  private:
    Buffer m_Buffer;
    size_t m_Size{};
    size_t m_Index{};
    void* m_Head{};
    D3D12_GPU_VIRTUAL_ADDRESS m_GpuHead{};
};

} // namespace GEngine
