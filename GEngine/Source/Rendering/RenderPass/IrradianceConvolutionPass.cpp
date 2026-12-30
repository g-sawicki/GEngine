#include "PCH.hpp"

#include "IrradianceConvolutionPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/IrradianceConvolution.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

IrradianceConvolutionPass::IrradianceConvolutionPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/irradiance_convolution_cs.cso")) {}

void IrradianceConvolutionPass::Dispatch(CommandList& commandList, const IrradianceConvolutionInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const IrradianceConvolutionConstants constants{
        .InputIndex = inputs.Input.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(),
    };

    const UINT groupCount = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<IrradianceConvolutionConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
