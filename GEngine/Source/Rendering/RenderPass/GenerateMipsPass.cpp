#include "PCH.hpp"

#include "GenerateMipsPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/GenerateMips.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

GenerateMipsPass::GenerateMipsPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/generate_mips_cs.cso")) {}

void GenerateMipsPass::Dispatch(CommandList& commandList, const GenerateMipsInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const auto outputMip = static_cast<uint16_t>(inputs.InputMip + 1);

    const GenerateMipsConstants constants{
        .InputIndex = inputs.CubeMap.GetCubeFacesSRVIndex(),
        .OutputIndex = inputs.CubeMap.GetUavIndex(outputMip),
        .InputMip = static_cast<float>(inputs.InputMip),
    };

    const UINT groupCount = DivideRoundUp(inputs.CubeMap.GetDesc().Width >> outputMip, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<GenerateMipsConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
