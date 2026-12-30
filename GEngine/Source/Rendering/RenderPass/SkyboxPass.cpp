#include "PCH.hpp"

#include "SkyboxPass.hpp"

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Skybox.h"
#include "Rendering/DrawMesh.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

SkyboxPass::SkyboxPass(Device& device, const DXGI_FORMAT colorFormat, const DXGI_FORMAT depthFormat)
    : m_PipelineState(CreatePipelineState(device, colorFormat, depthFormat)) {}

PipelineState SkyboxPass::CreatePipelineState(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat) {
    D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    };

    const Shader vertexShader{"Assets/Shaders/skybox_vs.cso"};
    const Shader pixelShader{"Assets/Shaders/skybox_ps.cso"};

    D3D12_RASTERIZER_DESC rasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    rasterizerState.CullMode = D3D12_CULL_MODE_NONE;

    D3D12_DEPTH_STENCIL_DESC depthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    depthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    depthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .VS = vertexShader.GetBytecode(),
        .PS = pixelShader.GetBytecode(),
        .BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT),
        .SampleMask = UINT_MAX,
        .RasterizerState = rasterizerState,
        .DepthStencilState = depthStencilState,
        .InputLayout = {inputLayout, static_cast<UINT>(std::size(inputLayout))},
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = 1,
        .RTVFormats = {colorFormat},
        .DSVFormat = depthFormat,
        .SampleDesc = {.Count = 1, .Quality = 0},
    };

    return PipelineState(device, psoDesc);
}

void SkyboxPass::Render(CommandList& commandList, const SkyboxInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    SetViewportAndScissor(commandList, inputs.Color.GetDesc().Width, inputs.Color.GetDesc().Height);

    const D3D12_CPU_DESCRIPTOR_HANDLE colorRtv = inputs.Color.GetRtvHandle();
    const D3D12_CPU_DESCRIPTOR_HANDLE depthDsv = inputs.Depth.GetDsvHandle();
    cmdList->OMSetRenderTargets(1, &colorRtv, FALSE, &depthDsv);
    cmdList->SetPipelineState(m_PipelineState.Get());

    const SkyboxConstants constants{.SkyboxIndex = inputs.Skybox.GetSrvIndex()};
    cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<SkyboxConstants>, &constants, 0);
    cmdList->SetGraphicsRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());

    DrawMesh(commandList, inputs.CubeMesh);
}

} // namespace GEngine::RenderPass
