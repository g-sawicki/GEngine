#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine {
class CommandList;
class Device;
} // namespace GEngine

namespace GEngine::RenderPass {

class PrefilterEnvMapPass {
  public:
    explicit PrefilterEnvMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(PrefilterEnvMapPass)

    void Dispatch(CommandList& commandList, uint32_t envMapSrvIndex, uint32_t outputUavIndex, uint32_t outputSize,
                  float roughness);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
