#include "PCH.hpp"

#include "ToneMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

ToneMapPass::ToneMapPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/tonemap_cs.cso")) {}

void ToneMapPass::Dispatch(CommandList& commandList, const ToneMapInputs& inputs, const ToneMapSettings& settings) {
    auto* cmdList = commandList.GetHandle();

    const ToneMapConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
        .TonemapMode = settings.Mode,
        .MaxWhite = settings.MaxWhite,
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<ToneMapConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
