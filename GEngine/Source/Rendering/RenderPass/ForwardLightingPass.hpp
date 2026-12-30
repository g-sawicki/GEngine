#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <span>

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
struct MeshBatch;
} // namespace GEngine

namespace GEngine::RenderPass {

struct ForwardLightingInputs {
    const Texture& ShadowMap;
    const Texture& Color;
    const Texture& Depth;
    const Buffer& SceneInfoCB;
    const Buffer& CascadedShadowMapsDataCB;
    std::span<const MeshBatch> Batches;
};

class ForwardLightingPass {
  public:
    ForwardLightingPass(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(ForwardLightingPass)

    void Render(CommandList& commandList, const ForwardLightingInputs& inputs);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
