#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"

namespace GEngine {
class Buffer;
class CommandList;
class Device;
} // namespace GEngine

namespace GEngine::RenderPass {

struct DeferredLightingInputs {
    uint32_t AlbedoSrvIndex;
    uint32_t NormalSrvIndex;
    uint32_t RoughnessMetallicSrvIndex;
    uint32_t AmbientOcclusionSrvIndex;
    uint32_t DepthSrvIndex;
    uint32_t ShadowMapSrvIndex;
    uint32_t HdrUavIndex;
};

class DeferredLightingPass {
  public:
    DeferredLightingPass(Device& device);

    GE_NO_COPY_NO_MOVE(DeferredLightingPass)

    void Dispatch(CommandList& commandList, const DeferredLightingInputs& inputs, const Buffer& sceneInfoCB,
                  const Buffer& cascadedShadowMapsDataCB, uint32_t width, uint32_t height);

  private:
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
