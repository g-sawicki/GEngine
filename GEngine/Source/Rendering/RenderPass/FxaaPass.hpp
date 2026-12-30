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

struct FxaaSettings {
    float Subpix{0.75f};
    float EdgeThreshold{0.166f};
    float EdgeThresholdMin{0.0833f};
};

struct FxaaInputs {
    const Texture& Input;
    const Texture& Output;
    const Buffer& SceneInfoCB;
};

/// FXAA 3.11 (quality preset 12). Expects gamma-space LDR input with luma in alpha.
class FxaaPass {
  public:
    explicit FxaaPass(Device& device);

    GE_NO_COPY_NO_MOVE(FxaaPass)

    void Dispatch(CommandList& commandList, const FxaaInputs& inputs, const FxaaSettings& settings);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
