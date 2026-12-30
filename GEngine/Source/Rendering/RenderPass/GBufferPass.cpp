#include "PCH.hpp"

#include "GBufferPass.hpp"

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Rendering/Components.hpp"
#include "Rendering/DrawMesh.hpp"
#include "Rendering/RenderPass/PassHelpers.hpp"

namespace GEngine::RenderPass {

GBufferPass::GBufferPass(Device& device, DXGI_FORMAT depthFormat)
    : m_PipelineState(CreatePipelineState(device, depthFormat)) {}

PipelineState GBufferPass::CreatePipelineState(Device& device, const DXGI_FORMAT depthFormat) {
    const Shader vertexShader{"Assets/Shaders/gbuffer_vs.cso"};
    const Shader pixelShader{"Assets/Shaders/gbuffer_ps.cso"};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .VS = vertexShader.GetBytecode(),
        .PS = pixelShader.GetBytecode(),
        .BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT),
        .SampleMask = UINT_MAX,
        .RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT),
        .DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT),
        .InputLayout = {kVertexLayout, static_cast<UINT>(std::size(kVertexLayout))},
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = static_cast<UINT>(kGBufferTargetCount),
        .DSVFormat = depthFormat,
        .SampleDesc = {.Count = 1, .Quality = 0},
    };
    std::ranges::transform(kGBufferTargets, psoDesc.RTVFormats, &GBufferTargetInfo::Format);

    return PipelineState(device, psoDesc);
}

void GBufferPass::OnRender(CommandList& commandList, const GBufferTextures& gBufferTextures,
                           const Texture& depthTexture, const Buffer& sceneInfoCB, std::span<const MeshBatch> batches) {
    auto* cmdList = commandList.GetHandle();

    std::array<D3D12_CPU_DESCRIPTOR_HANDLE, kGBufferTargetCount> renderTargetViews{};
    for (size_t i{}; i < kGBufferTargetCount; ++i) {
        const Texture& target = gBufferTextures.Targets[i];
        renderTargetViews[i] = target.GetRtvHandle();
        cmdList->ClearRenderTargetView(renderTargetViews[i], target.GetDesc().ClearValue.Color, 0, nullptr);
    }
    cmdList->ClearDepthStencilView(depthTexture.GetDsvHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    SetViewportAndScissor(commandList, gBufferTextures[GBufferTarget::Albedo].GetDesc().Width,
                          gBufferTextures[GBufferTarget::Albedo].GetDesc().Height);

    const D3D12_CPU_DESCRIPTOR_HANDLE depthDsv = depthTexture.GetDsvHandle();
    cmdList->OMSetRenderTargets(static_cast<UINT>(renderTargetViews.size()), renderTargetViews.data(), FALSE,
                                &depthDsv);

    cmdList->SetPipelineState(m_PipelineState.Get());
    cmdList->SetGraphicsRootConstantBufferView(1, sceneInfoCB.GetGPUVirtualAddress());
    for (const MeshBatch& batch : batches) {
        const GBufferConstants constants{
            .MaterialIndex = batch.MaterialIndex,
            .InstanceDataStart = batch.InstanceStart,
        };
        cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<GBufferConstants>, &constants, 0);

        DrawMesh(commandList, *batch.Mesh, batch.InstanceCount);
    }
}

} // namespace GEngine::RenderPass
