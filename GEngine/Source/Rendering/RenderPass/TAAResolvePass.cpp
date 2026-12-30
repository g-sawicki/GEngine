#include "PCH.hpp"

#include "TAAResolvePass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/TAAResolve.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

TAAResolvePass::TAAResolvePass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/taa_resolve_cs.cso")) {}

void TAAResolvePass::Dispatch(CommandList& commandList, const TAAResolveInputs& inputs, const TaaSettings& settings) {
    auto* cmdList = commandList.GetHandle();

    const TAAResolveConstants constants{
        .InputIndex = inputs.Current.GetSrvIndex(),
        .HistoryIndex = inputs.History.GetSrvIndex(),
        .MotionVectorsIndex = inputs.MotionVectors.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
        .BlendFactor = settings.BlendFactor,
        .HistoryValid = inputs.HistoryValid ? 1u : 0u,
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<TAAResolveConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
