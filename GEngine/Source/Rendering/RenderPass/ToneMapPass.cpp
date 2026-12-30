#include "PCH.hpp"

#include "ToneMapPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"

namespace GEngine::RenderPass {

ToneMapPass::ToneMapPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState ToneMapPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/tonemap_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void ToneMapPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex,
                           Buffer& sceneInfoBuffer, uint32_t width, uint32_t height, const ToneMapSettings& settings) {
    auto* cmdList = commandList.GetHandle();
    cmdList->SetPipelineState(m_PipelineState.Get());

    ToneMapConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputUavIndex,
        .TonemapMode = settings.Mode,
        .MaxWhite = settings.MaxWhite,
    };

    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<ToneMapConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoBuffer.GetGPUVirtualAddress());

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
