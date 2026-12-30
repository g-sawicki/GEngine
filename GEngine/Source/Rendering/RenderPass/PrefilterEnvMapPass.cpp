#include "PCH.hpp"

#include "PrefilterEnvMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/PrefilterEnvMap.h"

namespace GEngine::RenderPass {

PrefilterEnvMapPass::PrefilterEnvMapPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState PrefilterEnvMapPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/prefilter_env_map_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void PrefilterEnvMapPass::Dispatch(CommandList& commandList, uint32_t envMapSrvIndex, uint32_t outputUavIndex,
                                   uint32_t outputSize, float roughness) {
    auto* cmdList = commandList.GetHandle();

    const PrefilterEnvMapConstants constants{
        .InputIndex = envMapSrvIndex,
        .OutputIndex = outputUavIndex,
        .Roughness = roughness,
    };

    const UINT groupCount = DivideRoundUp(outputSize, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<PrefilterEnvMapConstants>, &constants, 0);
    cmdList->Dispatch(groupCount, groupCount, kCubeFaceCount);
}

} // namespace GEngine::RenderPass
