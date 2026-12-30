#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

#include <filesystem>

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
struct MeshGPU;
} // namespace GEngine

namespace GEngine::RenderPass {

struct CubeMapBakeInputs {
    const Texture& Input;
    const Texture& Output;
    const Buffer& CubeFaceCameraCB;
    const MeshGPU& CubeMesh;
};

class CubeMapBakePass {
  public:
    CubeMapBakePass(Device& device, DXGI_FORMAT outputFormat);

    GE_NO_COPY_NO_MOVE(CubeMapBakePass)

    void EquirectangularToCube(CommandList& commandList, const CubeMapBakeInputs& inputs);

    void ConvolveIrradiance(CommandList& commandList, const CubeMapBakeInputs& inputs);

  private:
    void RenderCubeFaces(CommandList& commandList, const PipelineState& pipelineState, const CubeMapBakeInputs& inputs);

    static PipelineState CreatePipelineState(Device& device, const std::filesystem::path& vertexShaderPath,
                                             const std::filesystem::path& pixelShaderPath, DXGI_FORMAT outputFormat);

    PipelineState m_EquirectangularToCubePipeline;
    PipelineState m_IrradianceConvolutionPipeline;
};

} // namespace GEngine::RenderPass
