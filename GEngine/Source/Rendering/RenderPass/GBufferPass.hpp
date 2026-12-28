#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/GBuffer.h"
#include "Rendering/Components.hpp"

#include <d3d12.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <utility>

namespace GEngine::RenderPass {

enum class GBufferTarget : uint8_t { Albedo, Normal, RoughnessMetallic, MotionVectors, Count };

inline constexpr size_t kGBufferTargetCount = std::to_underlying(GBufferTarget::Count);
static_assert(kGBufferTargetCount <= D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT);

inline constexpr TextureUsage kGBufferUsage = TextureUsage::RenderTarget | TextureUsage::ShaderResource;

struct GBufferTargetInfo {
    DXGI_FORMAT Format{DXGI_FORMAT_UNKNOWN};
    TextureUsage Usage{kGBufferUsage};
    float ClearValue{0.0f};
};

inline constexpr std::array<GBufferTargetInfo, kGBufferTargetCount> kGBufferTargets{{
    {.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB},
    {.Format = DXGI_FORMAT_R10G10B10A2_UNORM},
    {.Format = DXGI_FORMAT_R8G8_UNORM},
    {.Format = DXGI_FORMAT_R16G16_FLOAT,
     .Usage = kGBufferUsage | TextureUsage::UnorderedAccess,
     .ClearValue = kUnwrittenMotionVector},
}};
static_assert(std::ranges::none_of(kGBufferTargets, [](const GBufferTargetInfo& target) {
    return target.Format == DXGI_FORMAT_UNKNOWN;
}));

struct GBufferTextures {
    std::array<Texture, kGBufferTargetCount> Targets;

    [[nodiscard]] Texture& operator[](GBufferTarget target) noexcept { return Targets[std::to_underlying(target)]; }
    [[nodiscard]] const Texture& operator[](GBufferTarget target) const noexcept {
        return Targets[std::to_underlying(target)];
    }
};

class GBufferPass {
  public:
    GBufferPass(Device& device, const DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(GBufferPass)

    void OnRender(CommandList& commandList, const GBufferTextures& gBufferTextures, const Texture& depthTexture,
                  const Buffer& sceneInfoCB, std::span<const MeshBatch> batches);

  private:
    static RootSignature CreateRootSignature(Device& device);
    static PipelineState CreatePipelineState(Device& device, const RootSignature& rootSignature,
                                             const DXGI_FORMAT depthFormat);

    RootSignature m_RootSignature;
    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
