#include "PCH.hpp"

#include "ShadowPass.hpp"

#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Interop/ShadowPass.h"
#include "Rendering/DrawMesh.hpp"
#include "Scene/Model.hpp"

namespace GEngine::RenderPass {

ShadowPass::ShadowPass(Device& device, DXGI_FORMAT depthFormat)
    : m_RootSignature(CreateRootSignature(device)),
      m_OpaquePipelineState(CreatePipelineState(device, m_RootSignature, depthFormat, false)),
      m_AlphaTestedPipelineState(CreatePipelineState(device, m_RootSignature, depthFormat, true)) {}

RootSignature ShadowPass::CreateRootSignature(Device& device) {
    CD3DX12_ROOT_PARAMETER1 rootParams[3]{};
    rootParams[0].InitAsConstants(RootConstantCount<ShadowPassConstants>, 0);
    rootParams[1].InitAsConstantBufferView(1);
    rootParams[2].InitAsConstantBufferView(2);

    const D3D12_STATIC_SAMPLER_DESC sampler{
        .Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR,
        .AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
        .AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
        .AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP,
        .ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS,
        .MaxLOD = D3D12_FLOAT32_MAX,
        .ShaderRegister = 0,
        .ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL,
    };

    D3D12_ROOT_SIGNATURE_DESC1 rootSigDesc{};
    rootSigDesc.NumParameters = static_cast<UINT>(std::size(rootParams));
    rootSigDesc.pParameters = rootParams;
    rootSigDesc.NumStaticSamplers = 1;
    rootSigDesc.pStaticSamplers = &sampler;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
                        D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;

    return RootSignature(device, rootSigDesc);
}

PipelineState ShadowPass::CreatePipelineState(Device& device, const RootSignature& rootSignature,
                                              DXGI_FORMAT depthFormat, const bool isAlphaTested) {
    D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, UV), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
         0},
    };

    const Shader vertexShader{"Assets/Shaders/shadow_pass_vs.cso"};
    const Shader pixelShader{"Assets/Shaders/shadow_pass_ps.cso"};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSignature.Get(),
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

void ShadowPass::OnRender(CommandList& commandList, Texture& shadowMapTexture, const Buffer& cascadedShadowMapsDataCB,
                          const Buffer& sceneInfoCB, std::span<const std::vector<MeshBatch>> cascadeBatches) {
    auto* cmdList = commandList.GetHandle();

    uint32_t width = shadowMapTexture.GetDesc().Width;
    uint32_t height = shadowMapTexture.GetDesc().Height;
    D3D12_VIEWPORT viewport{0, 0, static_cast<FLOAT>(width), static_cast<FLOAT>(height), 0.0f, 1.0f};
    D3D12_RECT scissorRect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    cmdList->RSSetViewports(1, &viewport);
    cmdList->RSSetScissorRects(1, &scissorRect);

    cmdList->SetGraphicsRootSignature(m_RootSignature.Get());
    cmdList->SetGraphicsRootConstantBufferView(1, cascadedShadowMapsDataCB.GetGPUVirtualAddress());
    cmdList->SetGraphicsRootConstantBufferView(2, sceneInfoCB.GetGPUVirtualAddress());

    for (uint32_t cascadeIndex{}; cascadeIndex < cascadeBatches.size(); ++cascadeIndex) {
        const auto dsvIndex = static_cast<uint16_t>(cascadeIndex);
        const D3D12_CPU_DESCRIPTOR_HANDLE depthDsv = shadowMapTexture.GetDsvHandle(dsvIndex);
        cmdList->OMSetRenderTargets(0, nullptr, FALSE, &depthDsv);
        const D3D12_CLEAR_VALUE& clearValue = shadowMapTexture.GetDesc().ClearValue;
        cmdList->ClearDepthStencilView(depthDsv, D3D12_CLEAR_FLAG_DEPTH, clearValue.DepthStencil.Depth,
                                       clearValue.DepthStencil.Stencil, 0, nullptr);
        for (const MeshBatch& batch : cascadeBatches[cascadeIndex]) {
            const ShadowPassConstants constants{
                .CascadeIndex = cascadeIndex,
                .InstanceDataStart = batch.InstanceStart,
                .AlbedoIndex = batch.Material.AlbedoIndex,
                .AlphaCutoff = batch.Material.AlphaCutoff,
            };
            const bool isAlphaTested = batch.Material.AlphaCutoff > 0.0f;
            cmdList->SetPipelineState(isAlphaTested ? m_AlphaTestedPipelineState.Get() : m_OpaquePipelineState.Get());
            cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<ShadowPassConstants>, &constants, 0);

            DrawMesh(commandList, *batch.Mesh, batch.InstanceCount);
        }
    }
}

} // namespace GEngine::RenderPass
