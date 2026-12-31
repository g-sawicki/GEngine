#include "PCH.hpp"

#include "ForwardLightingPass.hpp"

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/ForwardLighting.h"
#include "Rendering/Components.hpp"
#include "Rendering/DrawMesh.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

ForwardLightingPass::ForwardLightingPass(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat)
    : m_PipelineState(CreatePipelineState(device, colorFormat, depthFormat)) {}

PipelineState ForwardLightingPass::CreatePipelineState(Device& device, DXGI_FORMAT colorFormat,
                                                       DXGI_FORMAT depthFormat) {
    const Shader vertexShader{"Assets/Shaders/default_vs.cso"};
    const Shader pixelShader{"Assets/Shaders/default_ps.cso"};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .VS = vertexShader.GetBytecode(),
        .PS = pixelShader.GetBytecode(),
        .BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT),
        .SampleMask = UINT_MAX,
        .RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT),
        .DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT),
        .InputLayout = {kVertexLayout, static_cast<UINT>(std::size(kVertexLayout))},
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = 1,
        .RTVFormats = {colorFormat},
        .DSVFormat = depthFormat,
        .SampleDesc = {.Count = 1, .Quality = 0},
    };

    return PipelineState(device, psoDesc);
}

void ForwardLightingPass::Render(CommandList& commandList, const ForwardLightingInputs& inputs) {
    auto* cmdList = commandList.GetHandle();
    cmdList->ClearRenderTargetView(inputs.Color.GetRtvHandle(), inputs.Color.GetDesc().ClearValue.Color, 0, nullptr);
    cmdList->ClearDepthStencilView(inputs.Depth.GetDsvHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    SetViewportAndScissor(commandList, inputs.Color.GetDesc().Width, inputs.Color.GetDesc().Height);

    const D3D12_CPU_DESCRIPTOR_HANDLE colorRtv = inputs.Color.GetRtvHandle();
    const D3D12_CPU_DESCRIPTOR_HANDLE depthDsv = inputs.Depth.GetDsvHandle();
    cmdList->OMSetRenderTargets(1, &colorRtv, FALSE, &depthDsv);
    cmdList->SetPipelineState(m_PipelineState.Get());

    cmdList->SetGraphicsRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetGraphicsRootConstantBufferView(2, inputs.CascadedShadowMapsDataCB.GetGPUVirtualAddress());

    ForwardLightingConstants constants{
        .ShadowIndex = inputs.ShadowMap.GetSrvIndex(),
    };
    for (const MeshBatch& batch : inputs.Batches) {
        constants.MaterialIndex = batch.Mesh->MaterialIndex;
        constants.InstanceDataStart = batch.InstanceStart;
        cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<ForwardLightingConstants>, &constants, 0);

        DrawMesh(commandList, *batch.Mesh, batch.InstanceCount);
    }
}

} // namespace GEngine::RenderPass
