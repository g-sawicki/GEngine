#include "PCH.hpp"

#include "GenerateMipsPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Interop/GenerateMips.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

GenerateMipsPass::GenerateMipsPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/generate_mips_cs.cso")) {}

void GenerateMipsPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex,
                                uint32_t outputSize, uint32_t inputMip) {
    auto* cmdList = commandList.GetHandle();

    const GenerateMipsConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputUavIndex,
        .InputMip = static_cast<float>(inputMip),
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<GenerateMipsConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
