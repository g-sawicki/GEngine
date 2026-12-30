#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

class BRDFLUTPass {
  public:
    explicit BRDFLUTPass(Device& device);

    GE_NO_COPY_NO_MOVE(BRDFLUTPass)

    void Dispatch(CommandList& commandList, const Texture& output);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
