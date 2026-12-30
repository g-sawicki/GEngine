#include "PCH.hpp"

#include "PipelineState.hpp"

#include "D3D12Common.hpp"
#include "Device.hpp"

namespace GEngine {

using namespace Microsoft::WRL;

PipelineState::PipelineState(Device& device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc) {
    ThrowIfFailed(device.Get()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_PipelineState)));
}

PipelineState::PipelineState(Device& device, const D3D12_COMPUTE_PIPELINE_STATE_DESC& desc) {
    ThrowIfFailed(device.Get()->CreateComputePipelineState(&desc, IID_PPV_ARGS(&m_PipelineState)));
}

} // namespace GEngine
