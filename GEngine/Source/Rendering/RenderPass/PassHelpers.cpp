#include "PCH.hpp"

#include "PassHelpers.hpp"

#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Shader.hpp"

namespace GEngine::RenderPass {

PipelineState CreateComputePipeline(Device& device, const std::filesystem::path& shaderPath) {
    const Shader computeShader{shaderPath};
    return PipelineState(device, D3D12_COMPUTE_PIPELINE_STATE_DESC{.CS = computeShader.GetBytecode()});
}

void SetViewportAndScissor(CommandList& commandList, const uint32_t width, const uint32_t height) {
    const D3D12_VIEWPORT viewport{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f};
    const D3D12_RECT scissorRect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};

    auto* cmdList = commandList.GetHandle();
    cmdList->RSSetViewports(1, &viewport);
    cmdList->RSSetScissorRects(1, &scissorRect);
}

} // namespace GEngine::RenderPass
