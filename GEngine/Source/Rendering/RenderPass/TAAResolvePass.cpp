#include "PCH.hpp"

#include "TAAResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/TAAResolve.h"

namespace GEngine::RenderPass {

TAAResolvePass::TAAResolvePass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState TAAResolvePass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/taa_resolve_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void TAAResolvePass::Dispatch(CommandList& commandList, const TAAResolveInputs& inputs, const Buffer& sceneInfoCB,
                              uint32_t width, uint32_t height, float blendFactor, bool historyValid) {
    auto* cmdList = commandList.GetHandle();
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
