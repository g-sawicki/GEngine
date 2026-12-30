#include "PCH.hpp"

#include "DeferredLightingPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Interop/DeferredLighting.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

DeferredLightingPass::DeferredLightingPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/deferred_lighting_cs.cso")) {}

void DeferredLightingPass::Dispatch(CommandList& commandList, const DeferredLightingInputs& inputs,
                                    const Buffer& sceneInfoCB, const Buffer& cascadedShadowMapsDataCB, uint32_t width,
                                    uint32_t height) {
    auto* cmdList = commandList.GetHandle();

    const DeferredLightingConstants constants{
        .AlbedoIndex = inputs.AlbedoSrvIndex,
        .NormalIndex = inputs.NormalSrvIndex,
        .RoughnessMetallicIndex = inputs.RoughnessMetallicSrvIndex,
        .AmbientOcclusionIndex = inputs.AmbientOcclusionSrvIndex,
        .DepthIndex = inputs.DepthSrvIndex,
        .ShadowIndex = inputs.ShadowMapSrvIndex,
        .HdrIndex = inputs.HdrUavIndex,
    };

    const UINT groupCountX = DivideRoundUp(width, 8u);
    const UINT groupCountY = DivideRoundUp(height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<DeferredLightingConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, sceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, cascadedShadowMapsDataCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
