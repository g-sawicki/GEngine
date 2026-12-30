#include "PCH.hpp"

#include "BlurPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Blur.h"

namespace GEngine::RenderPass {

BlurPass::BlurPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState BlurPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/blur_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void BlurPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, const Texture& outputTexture, bool horizontal,
                        const Buffer& sceneInfoBuffer, D3D12_GPU_VIRTUAL_ADDRESS blurWeights, uint32_t radius) {
    auto* cmdList = commandList.GetHandle();

    const BlurConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputTexture.GetUavIndex(),
        .Horizontal = horizontal ? 1u : 0u,
        .Radius = radius,
    };

    const UINT groupCountX = DivideRoundUp(outputTexture.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(outputTexture.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BlurConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoBuffer.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, blurWeights);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
