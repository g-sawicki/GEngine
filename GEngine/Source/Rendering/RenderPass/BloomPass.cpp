#include "PCH.hpp"

#include "BloomPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/Bloom.h"

namespace GEngine::RenderPass {

BloomPass::BloomPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState BloomPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/bloom_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void BloomPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex, bool horizontal,
                         const Buffer& sceneInfoBuffer, uint32_t width, uint32_t height,
                         D3D12_GPU_VIRTUAL_ADDRESS blurWeights, const BloomSettings& settings) {
    auto* cmdList = commandList.GetHandle();
    cmdList->SetPipelineState(m_PipelineState.Get());

    BloomConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputUavIndex,
        .Horizontal = horizontal ? 1u : 0u,
        .Radius = settings.Blur.GetRadius(),
        .Threshold = settings.Threshold,
        .Intensity = settings.Intensity,
    };

    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BloomConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoBuffer.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, blurWeights);

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
