#include "PCH.hpp"

#include "PrefilterEnvMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/PrefilterEnvMap.h"

namespace GEngine::RenderPass {

namespace {

constexpr UINT kCubeFaceCount = 6;

} // namespace

PrefilterEnvMapPass::PrefilterEnvMapPass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature PrefilterEnvMapPass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[1]{};
    rootParams[0].InitAsConstants(RootConstantCount<PrefilterEnvMapConstants>, 0);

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

PipelineState PrefilterEnvMapPass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/prefilter_env_map_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void PrefilterEnvMapPass::Dispatch(CommandList& commandList, uint32_t envMapSrvIndex, uint32_t outputUavIndex,
                                   uint32_t outputSize, float roughness) {
    auto* cmdList = commandList.GetHandle();

    const PrefilterEnvMapConstants constants{
        .InputIndex = envMapSrvIndex,
        .OutputIndex = outputUavIndex,
        .Roughness = roughness,
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<PrefilterEnvMapConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
