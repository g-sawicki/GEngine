#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"

#include <cstdint>

namespace GEngine::RenderPass {

class PrefilterEnvMapPass {
  public:
    explicit PrefilterEnvMapPass(Device& device);

    GE_NO_COPY_NO_MOVE(PrefilterEnvMapPass)

    void Dispatch(CommandList& commandList, uint32_t envMapSrvIndex, uint32_t outputUavIndex, uint32_t outputSize,
                  float roughness);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
