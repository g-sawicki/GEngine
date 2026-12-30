#include "PCH.hpp"

#include "DeferredLightingPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/DeferredLighting.h"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

DeferredLightingPass::DeferredLightingPass(Device& device)
    : m_PipelineState(CreateComputePipeline(device, "Assets/Shaders/deferred_lighting_cs.cso")) {}

void DeferredLightingPass::Dispatch(CommandList& commandList, const DeferredLightingInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    const DeferredLightingConstants constants{
        .AlbedoIndex = inputs.Albedo.GetSrvIndex(),
        .NormalIndex = inputs.Normal.GetSrvIndex(),
        .RoughnessMetallicIndex = inputs.RoughnessMetallic.GetSrvIndex(),
        .AmbientOcclusionIndex = inputs.AmbientOcclusion.GetSrvIndex(),
        .DepthIndex = inputs.Depth.GetSrvIndex(),
        .ShadowIndex = inputs.ShadowMap.GetSrvIndex(),
        .HdrIndex = inputs.Output.GetUavIndex(),
    };

    const UINT groupCountX = DivideRoundUp(inputs.Output.GetDesc().Width, 8u);
    const UINT groupCountY = DivideRoundUp(inputs.Output.GetDesc().Height, 8u);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetComputeRoot32BitConstants(0, RootConstantCount<DeferredLightingConstants>, &constants, 0);
    cmdList->SetComputeRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetComputeRootConstantBufferView(2, inputs.CascadedShadowMapsDataCB.GetGPUVirtualAddress());
    cmdList->Dispatch(groupCountX, groupCountY, 1);
}

} // namespace GEngine::RenderPass
