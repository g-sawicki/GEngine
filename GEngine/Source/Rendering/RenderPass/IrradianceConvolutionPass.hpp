#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct IrradianceConvolutionInputs {
    const Texture& Input;
    const Texture& Output;
};

class IrradianceConvolutionPass {
  public:
    explicit IrradianceConvolutionPass(Device& device);

    GE_NO_COPY_NO_MOVE(IrradianceConvolutionPass)

    void Dispatch(CommandList& commandList, const IrradianceConvolutionInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
