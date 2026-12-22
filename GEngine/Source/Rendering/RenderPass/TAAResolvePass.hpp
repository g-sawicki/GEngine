#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"

#include <cstdint>

namespace GEngine::RenderPass {

struct TAAResolveInputs {
    uint32_t CurrentSrvIndex;
    uint32_t HistorySrvIndex;
    uint32_t MotionVectorsSrvIndex;
    uint32_t OutputUavIndex;
};

class TAAResolvePass {
  public:
    explicit TAAResolvePass(Device& device);

    GE_NO_COPY_NO_MOVE(TAAResolvePass)

    void Dispatch(CommandList& commandList, const TAAResolveInputs& inputs, const Buffer& sceneInfoCB,
                  uint32_t width, uint32_t height, float blendFactor, bool historyValid);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
