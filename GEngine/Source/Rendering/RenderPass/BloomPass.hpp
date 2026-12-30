#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Rendering/BlurKernel.hpp"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct BloomSettings {
    float Threshold{1.0f};
    float Intensity{1.0f};
    BlurKernel Blur{{.Radius = 4, .Sigma = 1.75f}};
};

struct BloomInputs {
    const Texture& Input;
    const Texture& Output;
    const Buffer& SceneInfoCB;
    D3D12_GPU_VIRTUAL_ADDRESS BlurWeights;
    bool Horizontal;
};

class BloomPass {
  public:
    explicit BloomPass(Device& device);

    GE_NO_COPY_NO_MOVE(BloomPass)

    void Dispatch(CommandList& commandList, const BloomInputs& inputs, const BloomSettings& settings);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
