#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct EquirectangularToCubeMapInputs {
    const Texture& Input;
    const Texture& Output;
};

class EquirectangularToCubeMapPass {
  public:
    explicit EquirectangularToCubeMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(EquirectangularToCubeMapPass)

    void Dispatch(CommandList& commandList, const EquirectangularToCubeMapInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
