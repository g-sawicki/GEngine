#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine {
class CommandList;
class Device;
} // namespace GEngine

namespace GEngine::RenderPass {

class GenerateMipsPass {
  public:
    explicit GenerateMipsPass(Device& device);

    GE_NO_COPY_NO_MOVE(GenerateMipsPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex, uint32_t outputSize,
                  uint32_t inputMip);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
