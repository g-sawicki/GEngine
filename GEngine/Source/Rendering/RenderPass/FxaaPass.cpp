#include "PCH.hpp"

#include "FxaaPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Fxaa.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

FxaaPass::FxaaPass(Device& device) : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/fxaa_cs.cso")) {}

void FxaaPass::Dispatch(CommandList& commandList, const FxaaInputs& inputs, const FxaaSettings& settings) {
    auto* cmdList = commandList.GetHandle();

    const FxaaConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
        .Subpix = settings.Subpix,
        .EdgeThreshold = settings.EdgeThreshold,
        .EdgeThresholdMin = settings.EdgeThresholdMin,
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<FxaaConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
