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

class ForwardLightingPass {
  public:
    ForwardLightingPass(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(ForwardLightingPass)

    void OnRender(CommandList& commandList, const Texture& colorTexture, const Texture& depthTexture,
                  const Texture& shadowMapTexture, const Buffer& sceneInfoCB, const Buffer& cascadedShadowMapsDataCB,
                  std::span<const MeshBatch> batches);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
