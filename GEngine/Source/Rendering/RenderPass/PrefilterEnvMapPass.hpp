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

struct PrefilterEnvMapInputs {
    const Texture& EnvMap;
    const Texture& Output;
    uint16_t OutputMip;
    float Roughness;
};

class PrefilterEnvMapPass {
  public:
    explicit PrefilterEnvMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(PrefilterEnvMapPass)

    void Dispatch(CommandList& commandList, const PrefilterEnvMapInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
