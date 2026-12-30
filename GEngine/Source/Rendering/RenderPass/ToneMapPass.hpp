#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Interop/ToneMap.h"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
} // namespace GEngine

namespace GEngine::RenderPass {

struct ToneMapSettings {
    ToneMapMode Mode{ToneMapMode::ACES};
    float MaxWhite{4.0f};
};

class ToneMapPass {
  public:
    explicit ToneMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(ToneMapPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex, Buffer& sceneInfoBuffer,
                  uint32_t width, uint32_t height, const ToneMapSettings& settings);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
