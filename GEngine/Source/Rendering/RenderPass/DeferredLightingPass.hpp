#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
class Texture;
} // namespace GEngine

namespace GEngine::RenderPass {

struct DeferredLightingInputs {
    const Texture& Albedo;
    const Texture& Normal;
    const Texture& RoughnessMetallic;
    const Texture& AmbientOcclusion;
    const Texture& Depth;
    const Texture& ShadowMap;
    const Texture& Output;
    const Buffer& SceneInfoCB;
    const Buffer& CascadedShadowMapsDataCB;
};

class DeferredLightingPass {
  public:
    explicit DeferredLightingPass(Device& device);

    GE_NO_COPY_NO_MOVE(DeferredLightingPass)

    void Dispatch(CommandList& commandList, const DeferredLightingInputs& inputs);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
