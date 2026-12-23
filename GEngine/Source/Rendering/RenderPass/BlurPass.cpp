#include "PCH.hpp"

#include "BlurPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"

namespace GEngine::RenderPass {

BlurPass::BlurPass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature BlurPass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[3]{};
    rootParams[0].InitAsConstants(RootConstantCount<BlurConstants>, 0);
    rootParams[1].InitAsConstantBufferView(1);
    rootParams[2].InitAsConstantBufferView(2);

    D3D12_ROOT_SIGNATURE_DESC1 rootSigDesc{};
    rootSigDesc.NumParameters = static_cast<UINT>(std::size(rootParams));
    rootSigDesc.pParameters = rootParams;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

    return RootSignature(device, rootSigDesc);
}

PipelineState BlurPass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/blur_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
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

    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BlurConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoBuffer.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, blurWeights);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
