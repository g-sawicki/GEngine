#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <span>
#include <vector>

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
struct MeshBatch;
} // namespace GEngine

namespace GEngine::RenderPass {

class ShadowPass {
  public:
    ShadowPass(Device& device, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(ShadowPass)

    void OnRender(CommandList& commandList, Texture& shadowMapTexture, const Buffer& cascadedShadowMapsDataCB,
                  const Buffer& sceneInfoCB, std::span<const std::vector<MeshBatch>> cascadeBatches);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT depthFormat, bool isAlphaTested);

    PipelineState m_OpaquePipelineState;
    PipelineState m_AlphaTestedPipelineState;
};

} // namespace GEngine::RenderPass
