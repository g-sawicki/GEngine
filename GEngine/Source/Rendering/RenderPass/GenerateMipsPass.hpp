#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine {
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct GenerateMipsInputs {
    const Texture& CubeMap;
    uint16_t InputMip;
};

class GenerateMipsPass {
  public:
    explicit GenerateMipsPass(Device& device);

    GE_NO_COPY_NO_MOVE(GenerateMipsPass)

    void Dispatch(CommandList& commandList, const GenerateMipsInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
