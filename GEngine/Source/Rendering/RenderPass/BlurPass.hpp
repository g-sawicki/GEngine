#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Blur.h"

namespace GEngine::RenderPass {

class BlurPass {
  public:
    explicit BlurPass(Device& device);

    GE_NO_COPY_NO_MOVE(BlurPass)

    void Dispatch(CommandList& commandList, uint32_t inputSrvIndex, const Texture& outputTexture, bool horizontal,
                  const Buffer& sceneInfoBuffer, D3D12_GPU_VIRTUAL_ADDRESS blurWeights, uint32_t radius);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
