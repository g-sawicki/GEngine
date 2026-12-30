#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Interop/ToneMap.h"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct ToneMapSettings {
    ToneMapMode Mode{ToneMapMode::ACES};
    float MaxWhite{4.0f};
};

struct ToneMapInputs {
    const Texture& Input;
    const Texture& Output;
    const Buffer& SceneInfoCB;
};

class ToneMapPass {
  public:
    explicit ToneMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(ToneMapPass)

    void Dispatch(CommandList& commandList, const ToneMapInputs& inputs, const ToneMapSettings& settings);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
