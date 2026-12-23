#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Interop/Bloom.h"
#include "Rendering/BlurKernel.hpp"

namespace GEngine::RenderPass {

struct BloomSettings {
    float Threshold{1.0f};
    float Intensity{1.0f};
    BlurKernel Blur{{.Radius = 4, .Sigma = 1.75f}};
};

class BloomPass {
  public:
    explicit BloomPass(Device& device);

    GE_NO_COPY_NO_MOVE(BloomPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, uint32_t outputUavIndex, bool horizontal,
                  const Buffer& sceneInfoBuffer, uint32_t width, uint32_t height, D3D12_GPU_VIRTUAL_ADDRESS blurWeights,
                  const BloomSettings& settings);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
