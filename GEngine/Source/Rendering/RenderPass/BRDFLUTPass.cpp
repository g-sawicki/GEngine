#include "PCH.hpp"

#include "BRDFLUTPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/BRDFLUT.h"

namespace GEngine::RenderPass {

BRDFLUTPass::BRDFLUTPass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature BRDFLUTPass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[1]{};
    rootParams[0].InitAsConstants(RootConstantCount<BRDFLUTConstants>, 0);

    D3D12_ROOT_SIGNATURE_DESC1 rootSigDesc{};
    rootSigDesc.NumParameters = static_cast<UINT>(std::size(rootParams));
    rootSigDesc.pParameters = rootParams;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

    return RootSignature(device, rootSigDesc);
}

PipelineState BRDFLUTPass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/brdf_lut_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void BRDFLUTPass::Dispatch(CommandList& commandList, uint32_t outputUAVIndex, uint32_t outputSize) {
    auto* cmdList = commandList.GetHandle();

    const BRDFLUTConstants constants{
        .OutputIndex = outputUAVIndex,
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BRDFLUTConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, 1);
}

} // namespace GEngine::RenderPass
