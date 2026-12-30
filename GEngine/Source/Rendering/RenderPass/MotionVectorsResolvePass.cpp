#include "PCH.hpp"

#include "MotionVectorsResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/MotionVectorsResolve.h"

namespace GEngine::RenderPass {

MotionVectorsResolvePass::MotionVectorsResolvePass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState MotionVectorsResolvePass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/motion_vectors_resolve_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void MotionVectorsResolvePass::Dispatch(CommandList& commandList, uint32_t depthSrvIndex,
                                        uint32_t motionVectorsUavIndex, const Buffer& sceneInfoCB, uint32_t width,
                                        uint32_t height) {
    auto* cmdList = commandList.GetHandle();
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
