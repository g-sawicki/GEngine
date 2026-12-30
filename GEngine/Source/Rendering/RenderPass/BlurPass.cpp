#include "PCH.hpp"

#include "BlurPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Blur.h"
#include "Rendering/BlurKernel.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

BlurPass::BlurPass(Device& device) : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/blur_cs.cso")) {}

void BlurPass::Dispatch(CommandList& commandList, const BlurInputs& inputs, const BlurKernel& kernel) {
    auto* cmdList = commandList.GetHandle();

    const BlurConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
        .Horizontal = inputs.Horizontal ? 1u : 0u,
        .Radius = kernel.GetRadius(),
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BlurConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(2, inputs.BlurWeights);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
