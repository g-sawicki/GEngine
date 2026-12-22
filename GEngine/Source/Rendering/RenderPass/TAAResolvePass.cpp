#include "PCH.hpp"

#include "TAAResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/TAAResolve.h"

namespace GEngine::RenderPass {

TAAResolvePass::TAAResolvePass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature TAAResolvePass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[2]{};
    rootParams[0].InitAsConstants(RootConstantCount<TAAResolveConstants>, 0);
    rootParams[1].InitAsConstantBufferView(1);

    // History is reprojected to sub-pixel positions, so it needs filtered taps.
    const D3D12_STATIC_SAMPLER_DESC linearClampSampler{
        .Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR,
        .AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
        .AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
        .AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
        .ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER,
        .MaxLOD = D3D12_FLOAT32_MAX,
        .ShaderRegister = 0,
        .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL,
    };

    D3D12_ROOT_SIGNATURE_DESC1 rootSigDesc{};
    rootSigDesc.NumParameters = static_cast<UINT>(std::size(rootParams));
    rootSigDesc.pParameters = rootParams;
    rootSigDesc.NumStaticSamplers = 1;
    rootSigDesc.pStaticSamplers = &linearClampSampler;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

    return RootSignature(device, rootSigDesc);
}

PipelineState TAAResolvePass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/taa_resolve_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void TAAResolvePass::Dispatch(CommandList& commandList, const TAAResolveInputs& inputs, const Buffer& sceneInfoCB,
                              uint32_t width, uint32_t height, float blendFactor, bool historyValid) {
    auto* cmdList = commandList.GetHandle();
    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());

    const TAAResolveConstants constants{
        .InputIndex = inputs.CurrentSrvIndex,
        .HistoryIndex = inputs.HistorySrvIndex,
        .MotionVectorsIndex = inputs.MotionVectorsSrvIndex,
        .OutputIndex = inputs.OutputUavIndex,
        .BlendFactor = blendFactor,
        .HistoryValid = static_cast<uint32_t>(historyValid),
    };
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<TAAResolveConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoCB.GetGPUVirtualAddress());

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
