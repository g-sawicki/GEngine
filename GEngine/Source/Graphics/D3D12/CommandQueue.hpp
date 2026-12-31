#pragma once

#include "Core/Utility/Defines.hpp"

namespace GEngine {

class Device;

class CommandQueue {
  public:
    CommandQueue(Device& device, D3D12_COMMAND_LIST_TYPE type);

    GE_NO_COPY_DEFAULT_MOVE(CommandQueue)

    [[nodiscard]] ID3D12CommandQueue* GetHandle() const noexcept { return m_CommandQueue.Get(); }
    [[nodiscard]] uint64_t GetTimestampFrequency() const;

    void ExecuteCommandLists(std::span<ID3D12CommandList* const> commandLists) noexcept;

  private:
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_CommandQueue;
};

} // namespace GEngine
