#include "PCH.hpp"

#include "GenerateMipsPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/GenerateMips.h"

namespace GEngine::RenderPass {

GenerateMipsPass::GenerateMipsPass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature GenerateMipsPass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[1]{};
    rootParams[0].InitAsConstants(RootConstantCount<GenerateMipsConstants>, 0);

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

PipelineState GenerateMipsPass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/generate_mips_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void GenerateMipsPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex,
                                uint32_t outputSize, uint32_t inputMip) {
    auto* cmdList = commandList.GetHandle();

    const GenerateMipsConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputUavIndex,
        .InputMip = static_cast<float>(inputMip),
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<GenerateMipsConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
