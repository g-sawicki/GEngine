#include "PCH.hpp"

#include "MotionVectorsResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/MotionVectorsResolve.h"

namespace GEngine::RenderPass {

MotionVectorsResolvePass::MotionVectorsResolvePass(Device& device)
    : m_RootSignature(CreateRootSignature(device)), m_PipelineState(CreatePipelineState(device, m_RootSignature)) {}

RootSignature MotionVectorsResolvePass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[2]{};
    rootParams[0].InitAsConstants(RootConstantCount<MotionVectorsResolveConstants>, 0);
    rootParams[1].InitAsConstantBufferView(1);

    D3D12_ROOT_SIGNATURE_DESC1 rootSigDesc{};
    rootSigDesc.NumParameters = static_cast<UINT>(std::size(rootParams));
    rootSigDesc.pParameters = rootParams;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

    return RootSignature(device, rootSigDesc);
}

PipelineState MotionVectorsResolvePass::CreatePipelineState(Device& device, const RootSignature& rootSignature) {
    const Shader computeShader{"Assets/Shaders/motion_vectors_resolve_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void MotionVectorsResolvePass::Dispatch(CommandList& commandList, uint32_t depthSrvIndex,
                                        uint32_t motionVectorsUavIndex, const Buffer& sceneInfoCB, uint32_t width,
                                        uint32_t height) {
    auto* cmdList = commandList.GetHandle();
    cmdList->SetComputeRootSignature(m_RootSignature.Get());
    cmdList->SetPipelineState(m_PipelineState.Get());

    const MotionVectorsResolveConstants constants{
        .DepthIndex = depthSrvIndex,
        .MotionVectorsIndex = motionVectorsUavIndex,
    };
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<MotionVectorsResolveConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoCB.GetGPUVirtualAddress());

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
