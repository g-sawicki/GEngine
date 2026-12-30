#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
struct MeshGPU;
} // namespace GEngine

namespace GEngine::RenderPass {

class SkyboxPass {
  public:
    SkyboxPass(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(SkyboxPass)

    void OnRender(CommandList& commandList, const MeshGPU& cubeMesh, const Texture& colorTexture,
                  const Texture& depthTexture, uint32_t skyboxSrvIndex, Buffer& sceneInfoCB);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
