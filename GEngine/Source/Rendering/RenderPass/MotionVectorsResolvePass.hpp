#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <cstdint>

namespace GEngine::RenderPass {

class MotionVectorsResolvePass {
  public:
    explicit MotionVectorsResolvePass(Device& device);

    GE_NO_COPY_NO_MOVE(MotionVectorsResolvePass)

    void Dispatch(CommandList& commandList, uint32_t depthSrvIndex, uint32_t motionVectorsUavIndex,
                  const Buffer& sceneInfoCB, uint32_t width, uint32_t height);

  private:
    static PipelineState CreatePipelineState(Device& device);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
