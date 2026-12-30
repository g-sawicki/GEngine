#include "PCH.hpp"

#include "GenerateMipsPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/GenerateMips.h"

namespace GEngine::RenderPass {

GenerateMipsPass::GenerateMipsPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState GenerateMipsPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/generate_mips_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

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
