#include "PCH.hpp"

#include "ShadowPass.hpp"

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/ShadowPass.h"
#include "Rendering/Components.hpp"
#include "Rendering/DrawMesh.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"
#include "Scene/Model.hpp"

namespace GEngine::RenderPass {

ShadowPass::ShadowPass(Device& device, DXGI_FORMAT depthFormat)
    : m_OpaquePipelineState(CreatePipelineState(device, depthFormat, false)),
      m_AlphaTestedPipelineState(CreatePipelineState(device, depthFormat, true)) {}

PipelineState ShadowPass::CreatePipelineState(Device& device, DXGI_FORMAT depthFormat, const bool isAlphaTested) {
    D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, UV), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
         0},
    };

    const Shader vertexShader{"Assets/Shaders/shadow_pass_vs.cso"};
    const Shader pixelShader{"Assets/Shaders/shadow_pass_ps.cso"};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .VS = vertexShader.GetBytecode(),
        .PS = isAlphaTested ? pixelShader.GetBytecode() : D3D12_SHADER_BYTECODE{},
        .BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT),
        .SampleMask = UINT_MAX,
        .RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT),
        .DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT),
        .InputLayout = {inputLayout, static_cast<UINT>(std::size(inputLayout))},
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = 0,
        .RTVFormats = {},
        .DSVFormat = depthFormat,
        .SampleDesc = {.Count = 1, .Quality = 0},
    };

    return PipelineState(device, psoDesc);
}

void ShadowPass::Render(CommandList& commandList, const ShadowInputs& inputs) {
    auto* cmdList = commandList.GetHandle();

    SetViewportAndScissor(commandList, inputs.ShadowMap.GetDesc().Width, inputs.ShadowMap.GetDesc().Height);

    cmdList->SetGraphicsRootConstantBufferView(1, inputs.SceneInfoCB.GetGPUVirtualAddress());
    cmdList->SetGraphicsRootConstantBufferView(2, inputs.CascadedShadowMapsDataCB.GetGPUVirtualAddress());

    for (uint32_t cascadeIndex{}; cascadeIndex < inputs.CascadeBatches.size(); ++cascadeIndex) {
        const auto dsvIndex = static_cast<uint16_t>(cascadeIndex);
        const D3D12_CPU_DESCRIPTOR_HANDLE depthDsv = inputs.ShadowMap.GetDsvHandle(dsvIndex);
        cmdList->OMSetRenderTargets(0, nullptr, FALSE, &depthDsv);
        const D3D12_CLEAR_VALUE& clearValue = inputs.ShadowMap.GetDesc().ClearValue;
        cmdList->ClearDepthStencilView(depthDsv, D3D12_CLEAR_FLAG_DEPTH, clearValue.DepthStencil.Depth,
                                       clearValue.DepthStencil.Stencil, 0, nullptr);
        for (const MeshBatch& batch : inputs.CascadeBatches[cascadeIndex]) {
            const ShadowPassConstants constants{
                .MaterialIndex = batch.Mesh->MaterialIndex,
                .InstanceDataStart = batch.InstanceStart,
                .CascadeIndex = cascadeIndex,
            };
            cmdList->SetPipelineState(batch.Mesh->AlphaTested ? m_AlphaTestedPipelineState.Get()
                                                              : m_OpaquePipelineState.Get());
            cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<ShadowPassConstants>, &constants, 0);

            DrawMesh(commandList, *batch.Mesh, batch.InstanceCount);
        }
    }
}

} // namespace GEngine::RenderPass
