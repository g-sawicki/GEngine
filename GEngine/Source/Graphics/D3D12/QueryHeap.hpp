#pragma once

#include "Core/Utility/Defines.hpp"

#include <d3d12.h>
#include <wrl/client.h>

namespace GEngine {

class Buffer;
class CommandList;
class Device;

class QueryHeap {
  public:
    QueryHeap(Device& device, uint32_t timestampCount);

    GE_NO_COPY_NO_MOVE(QueryHeap)

    void WriteTimestamp(CommandList& commandList, uint32_t slot) const;
    void ResolveTimestamps(CommandList& commandList, uint32_t count, const Buffer& destination,
                           uint64_t destinationOffset) const;

  private:
    Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_QueryHeap;
};

} // namespace GEngine
