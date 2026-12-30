#include "PCH.hpp"

#include "DeferredLightingPass.hpp"

#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/DeferredLighting.h"

namespace GEngine::RenderPass {

DeferredLightingPass::DeferredLightingPass(Device& device) : m_PipelineState(CreatePipelineState(device)) {}

PipelineState DeferredLightingPass::CreatePipelineState(Device& device) {
    const Shader computeShader{"Assets/Shaders/deferred_lighting_cs.cso"};

    D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc{
        .CS = computeShader.GetBytecode(),
    };

    return PipelineState(device, psoDesc);
}

void DeferredLightingPass::Dispatch(CommandList& commandList, uint32_t albedoIndex, uint32_t normalIndex,
                                    uint32_t roughnessMetallicIndex, uint32_t ambientOcclusionIndex,
                                    uint32_t depthIndex, uint32_t shadowMapIndex, uint32_t hdrIndex,
                                    const Buffer& sceneInfoCB, const Buffer& cascadedShadowMapsDataCB, uint32_t width,
                                    uint32_t height) {
    auto* cmdList = commandList.GetHandle();

    DeferredLightingConstants constants{
        .AlbedoIndex = albedoIndex,
        .NormalIndex = normalIndex,
        .RoughnessMetallicIndex = roughnessMetallicIndex,
        .AmbientOcclusionIndex = ambientOcclusionIndex,
        .DepthIndex = depthIndex,
        .ShadowIndex = shadowMapIndex,
        .HdrIndex = hdrIndex,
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
