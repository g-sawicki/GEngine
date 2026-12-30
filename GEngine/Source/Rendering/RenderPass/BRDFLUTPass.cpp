#include "PCH.hpp"

#include "BRDFLUTPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Interop/BRDFLUT.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

BRDFLUTPass::BRDFLUTPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/brdf_lut_cs.cso")) {}

void BRDFLUTPass::Dispatch(CommandList& commandList, uint32_t outputUAVIndex, uint32_t outputSize) {
    auto* cmdList = commandList.GetHandle();

    const BRDFLUTConstants constants{
        .OutputIndex = outputUAVIndex,
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<BRDFLUTConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, 1);
}

} // namespace GEngine::RenderPass
