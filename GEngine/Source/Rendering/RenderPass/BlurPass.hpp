#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

class BlurPass {
  public:
    explicit BlurPass(Device& device);

    GE_NO_COPY_NO_MOVE(BlurPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, const Texture& outputTexture, bool horizontal,
                  const Buffer& sceneInfoBuffer, D3D12_GPU_VIRTUAL_ADDRESS blurWeights, uint32_t radius);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
