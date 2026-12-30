#pragma once

#include "Graphics/D3D12/PipelineState.hpp"

#include <d3d12.h>

#include <cstdint>
#include <filesystem>

namespace GEngine {
class CommandList;
class Device;
} // namespace GEngine

namespace GEngine::RenderPass {

/// Input layout matching Vertex.
inline constexpr D3D12_INPUT_ELEMENT_DESC kVertexLayout[]{
    {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
};

[[nodiscard]] PipelineState CreateComputePipeline(Device& device, const std::filesystem::path& shaderPath);

void SetViewportAndScissor(CommandList& commandList, uint32_t width, uint32_t height);

} // namespace GEngine::RenderPass
