#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class BlurKernel;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct BlurInputs {
    const Texture& Input;
    const Texture& Output;
    D3D12_GPU_VIRTUAL_ADDRESS BlurWeights;
    bool Horizontal;
};

class BlurPass {
  public:
    explicit BlurPass(Device& device);

    GE_NO_COPY_NO_MOVE(BlurPass)

    void Dispatch(CommandList& commandList, const BlurInputs& inputs, const BlurKernel& kernel);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
