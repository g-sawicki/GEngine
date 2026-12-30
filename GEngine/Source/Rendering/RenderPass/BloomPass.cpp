#include "PCH.hpp"

#include "BloomPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Bloom.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

BloomPass::BloomPass(Device& device) : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/bloom_cs.cso")) {}

void BloomPass::Dispatch(CommandList& commandList, const BloomInputs& inputs, const BloomSettings& settings) {
    auto* cmdList = commandList.GetHandle();

    const BloomConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
        .Horizontal = inputs.Horizontal ? 1u : 0u,
        .Radius = settings.Blur.GetRadius(),
        .Threshold = settings.Threshold,
        .Intensity = settings.Intensity,
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BloomConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, inputs.BlurWeights);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
