#include "PCH.hpp"

#include "FxaaPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Interop/Fxaa.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

FxaaPass::FxaaPass(Device& device) : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/fxaa_cs.cso")) {}

void FxaaPass::Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex,
                        Buffer& sceneInfoBuffer, uint32_t width, uint32_t height, const FxaaSettings& settings) {
    auto* cmdList = commandList.GetHandle();
    cmdList->SetPipelineState(m_PipelineState.Get());

    FxaaConstants constants{
        .InputIndex = inputSrvIndex,
        .OutputIndex = outputUavIndex,
        .Subpix = settings.Subpix,
        .EdgeThreshold = settings.EdgeThreshold,
        .EdgeThresholdMin = settings.EdgeThresholdMin,
    };

    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<FxaaConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoBuffer.GetGPUVirtualAddress());

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
