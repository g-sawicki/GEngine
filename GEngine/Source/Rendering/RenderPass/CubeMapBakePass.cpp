#include "PCH.hpp"

#include "CubeMapBakePass.hpp"

#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Shader.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/CubeMapBake.h"
#include "Rendering/DrawMesh.hpp"

namespace GEngine::RenderPass {

CubeMapBakePass::CubeMapBakePass(Device& device, DXGI_FORMAT outputFormat)
    : m_EquirectangularToCubePipeline(CreatePipelineState(device, "Assets/Shaders/equirectangular_to_cubemap_vs.cso",
                                                          "Assets/Shaders/equirectangular_to_cubemap_ps.cso",
                                                          outputFormat)),
      m_IrradianceConvolutionPipeline(CreatePipelineState(device, "Assets/Shaders/cubemap_convolution_vs.cso",
                                                          "Assets/Shaders/cubemap_convolution_ps.cso", outputFormat)) {}

PipelineState CubeMapBakePass::CreatePipelineState(Device& device, const std::filesystem::path& vertexShaderPath,
                                                   const std::filesystem::path& pixelShaderPath,
                                                   DXGI_FORMAT outputFormat) {
    D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    };

    const Shader vertexShader{vertexShaderPath};
    const Shader pixelShader{pixelShaderPath};

    D3D12_RASTERIZER_DESC rasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    rasterizerState.CullMode = D3D12_CULL_MODE_NONE;

    D3D12_DEPTH_STENCIL_DESC depthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    depthStencilState.DepthEnable = FALSE;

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
        .RTVFormats = {outputFormat},
        .DSVFormat = DXGI_FORMAT_UNKNOWN,
        .SampleDesc = {.Count = 1, .Quality = 0},
    };

    return PipelineState(device, psoDesc);
}

void CubeMapBakePass::EquirectangularToCube(CommandList& commandList, const Texture& cubeMapTexture,
                                            uint32_t panoramaSrvIndex, Buffer& cubeFaceCameraBuffer,
                                            const MeshGPU& cubeMesh) {
    RenderCubeFaces(commandList, m_EquirectangularToCubePipeline, cubeMapTexture, panoramaSrvIndex,
                    cubeFaceCameraBuffer, cubeMesh);
}

void CubeMapBakePass::ConvolveIrradiance(CommandList& commandList, const Texture& irradianceTexture,
                                         uint32_t cubeMapSrvIndex, Buffer& cubeFaceCameraBuffer,
                                         const MeshGPU& cubeMesh) {
    RenderCubeFaces(commandList, m_IrradianceConvolutionPipeline, irradianceTexture, cubeMapSrvIndex,
                    cubeFaceCameraBuffer, cubeMesh);
}

void CubeMapBakePass::RenderCubeFaces(CommandList& commandList, PipelineState& pipelineState,
                                      const Texture& targetTexture, uint32_t inputSrvIndex,
                                      const Buffer& cubeFaceCameraBuffer, const MeshGPU& cubeMesh) {
    auto* cmdList = commandList.GetHandle();

    const D3D12_VIEWPORT viewport{0.0f,
                                  0.0f,
                                  static_cast<float>(targetTexture.GetDesc().Width),
                                  static_cast<float>(targetTexture.GetDesc().Height),
                                  0.0f,
                                  1.0f};
    const D3D12_RECT scissorRect{0, 0, static_cast<LONG>(targetTexture.GetDesc().Width),
                                 static_cast<LONG>(targetTexture.GetDesc().Height)};
    cmdList->RSSetViewports(1, &viewport);
    cmdList->RSSetScissorRects(1, &scissorRect);

    cmdList->SetPipelineState(pipelineState.Get());
    cmdList->SetGraphicsRootConstantBufferView(2, cubeFaceCameraBuffer.GetGPUVirtualAddress());

    for (uint16_t i{}; i < kCubeFaceCount; ++i) {
        const D3D12_CPU_DESCRIPTOR_HANDLE colorRtv = targetTexture.GetRtvHandle(i);
        cmdList->OMSetRenderTargets(1, &colorRtv, FALSE, nullptr);

        CubeMapBakeConstants constants{.InputIndex = inputSrvIndex, .CameraIndex = i};
        cmdList->SetGraphicsRoot32BitConstants(0, RootConstantCount<CubeMapBakeConstants>, &constants, 0);

        DrawMesh(commandList, cubeMesh);
    }
}

} // namespace GEngine::RenderPass
