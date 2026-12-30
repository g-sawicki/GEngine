#include "PCH.hpp"

#include "PrefilterEnvMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/PrefilterEnvMap.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

PrefilterEnvMapPass::PrefilterEnvMapPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/prefilter_env_map_cs.cso")) {}

void PrefilterEnvMapPass::Dispatch(CommandList& commandList, const PrefilterEnvMapInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const PrefilterEnvMapConstants constants{
        .InputIndex = inputs.EnvMap.GetSrvIndex(),
        .OutputIndex = inputs.Output.GetUavIndex(inputs.OutputMip),
        .Roughness = inputs.Roughness,
    };

    const UINT groupCount = DivideRoundUp(inputs.Output.GetDesc().Width >> inputs.OutputMip, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<PrefilterEnvMapConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
