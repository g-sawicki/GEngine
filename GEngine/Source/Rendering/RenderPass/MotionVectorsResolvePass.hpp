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

struct MotionVectorsResolveInputs {
    const Texture& Depth;
    const Texture& MotionVectors;
    const Buffer& SceneInfoCB;
};

class MotionVectorsResolvePass {
  public:
    explicit MotionVectorsResolvePass(Device& device);

    GE_NO_COPY_NO_MOVE(MotionVectorsResolvePass)

    void Dispatch(CommandList& commandList, const MotionVectorsResolveInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
