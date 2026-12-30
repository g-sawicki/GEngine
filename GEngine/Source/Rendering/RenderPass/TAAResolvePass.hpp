#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct TaaSettings {
    uint32_t JitterSampleCount{8};
    float BlendFactor{0.1f};
};

struct TAAResolveInputs {
    const Texture& Current;
    const Texture& History;
    const Texture& MotionVectors;
    const Texture& Output;
    const Buffer& SceneInfoCB;
    bool HistoryValid;
};

class TAAResolvePass {
  public:
    explicit TAAResolvePass(Device& device);

    GE_NO_COPY_NO_MOVE(TAAResolvePass)

    void Dispatch(CommandList& commandList, const TAAResolveInputs& inputs, const TaaSettings& settings);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
