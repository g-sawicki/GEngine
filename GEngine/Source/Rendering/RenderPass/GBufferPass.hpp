#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/GBuffer.h"

#include <d3d12.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <utility>

namespace GEngine {
class Buffer;
class CommandList;
class Device;
struct MeshBatch;
} // namespace GEngine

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

struct GBufferInputs {
    const GBufferTextures& GBuffer;
    const Texture& Depth;
    const Buffer& SceneInfoCB;
    std::span<const MeshBatch> Batches;
};

class GBufferPass {
  public:
    GBufferPass(Device& device, const DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(GBufferPass)

    void Render(CommandList& commandList, const GBufferInputs& inputs);

  private:
    static PipelineState CreatePipelineState(Device& device, const DXGI_FORMAT depthFormat);

    PipelineState m_PipelineState;
};

} // namespace GEngine::RenderPass
