#include "PCH.hpp"

#include "QueryHeap.hpp"

#include "Buffer.hpp"
#include "CommandList.hpp"
#include "D3D12Common.hpp"
#include "Device.hpp"

namespace GEngine {

QueryHeap::QueryHeap(Device& device, const uint32_t timestampCount) {
    const D3D12_QUERY_HEAP_DESC desc{.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP, .Count = timestampCount};
    ThrowIfFailed(device.Get()->CreateQueryHeap(&desc, IID_PPV_ARGS(&m_QueryHeap)));
}

void QueryHeap::WriteTimestamp(CommandList& commandList, const uint32_t slot) const {
    commandList.GetHandle()->EndQuery(m_QueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, slot);
}

void QueryHeap::ResolveTimestamps(CommandList& commandList, const uint32_t count, const Buffer& destination,
                                  const uint64_t destinationOffset) const {
    commandList.GetHandle()->ResolveQueryData(m_QueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, count,
                                              destination.GetResource(), destinationOffset);
}

} // namespace GEngine
