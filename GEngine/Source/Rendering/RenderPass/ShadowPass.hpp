#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Rendering/Components.hpp"

#include <span>
#include <vector>

namespace GEngine::RenderPass {

class ShadowPass {
  public:
    ShadowPass(Device& device, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(ShadowPass)

    void OnRender(CommandList& commandList, Texture& shadowMapTexture, const Buffer& cascadedShadowMapsDataCB,
                  const Buffer& sceneInfoCB, std::span<const std::vector<MeshBatch>> cascadeBatches);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature,
                                             DXGI_FORMAT depthFormat, bool isAlphaTested);

    RootSignature m_RootSignature;
    PipelineState m_OpaquePipelineState;
    PipelineState m_AlphaTestedPipelineState;
};

} // namespace GEngine::RenderPass
