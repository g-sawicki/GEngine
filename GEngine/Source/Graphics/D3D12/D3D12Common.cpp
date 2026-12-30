#include "PCH.hpp"

#include "D3D12Common.hpp"

namespace GEngine {

void ThrowIfFailed(HRESULT hr, const std::source_location& loc) {
    if (FAILED(hr))
        throw std::runtime_error(
            std::format("{}:{} HRESULT: 0x{:08X}", loc.file_name(), loc.line(), static_cast<unsigned>(hr)));
}

void TransitionResource(ID3D12GraphicsCommandList* cmdList, ID3D12Resource* resource,
                        const D3D12_RESOURCE_STATES before, const D3D12_RESOURCE_STATES after) {
    const CD3DX12_RESOURCE_BARRIER barrier{CD3DX12_RESOURCE_BARRIER::Transition(resource, before, after)};
    cmdList->ResourceBarrier(1, &barrier);
}

} // namespace GEngine
