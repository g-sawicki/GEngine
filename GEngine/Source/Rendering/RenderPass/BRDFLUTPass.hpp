#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine::RenderPass {

class BRDFLUTPass {
  public:
    explicit BRDFLUTPass(Device& device);

    GE_NO_COPY_NO_MOVE(BRDFLUTPass)

    void Dispatch(CommandList& commandList, uint32_t outputUAVIndex, uint32_t outputSize);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
