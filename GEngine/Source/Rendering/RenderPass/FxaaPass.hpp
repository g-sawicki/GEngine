#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Interop/Fxaa.h"

namespace GEngine::RenderPass {

struct FxaaSettings {
    bool Enabled{true};
    float Subpix{0.75f};
    float EdgeThreshold{0.166f};
    float EdgeThresholdMin{0.0833f};
};

/// FXAA 3.11 (quality preset 12). Expects gamma-space LDR input with luma in alpha.
class FxaaPass {
  public:
    explicit FxaaPass(Device& device);

    GE_NO_COPY_NO_MOVE(FxaaPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex, Buffer& sceneInfoBuffer,
                  uint32_t width, uint32_t height, const FxaaSettings& settings);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
