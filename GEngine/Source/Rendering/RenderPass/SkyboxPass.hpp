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

struct SkyboxInputs {
    const Texture& Skybox;
    const Texture& Color;
    const Texture& Depth;
    const Buffer& SceneInfoCB;
    const MeshGPU& CubeMesh;
};

class SkyboxPass {
  public:
    SkyboxPass(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(SkyboxPass)

    void Render(CommandList& commandList, const SkyboxInputs& inputs);

  private:
    static PipelineState CreatePipelineState(Device& device, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
