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

struct ShadowInputs {
    const Texture& ShadowMap;
    const Buffer& SceneInfoCB;
    const Buffer& CascadedShadowMapsDataCB;
    std::span<const std::vector<MeshBatch>> CascadeBatches;
};

class ShadowPass {
  public:
    ShadowPass(Device& device, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(ShadowPass)

    void Render(CommandList& commandList, const ShadowInputs& inputs);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT depthFormat, bool isAlphaTested);

    PipelineState m_OpaquePipelineState;
    PipelineState m_AlphaTestedPipelineState;
};

} // namespace GEngine::RenderPass
