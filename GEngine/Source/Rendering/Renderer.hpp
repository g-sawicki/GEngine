#pragma once

#include "Scene/AssetManager.hpp"
#include "Scene/Scene.hpp"

#include "Core/UI/UiOverlay.hpp"
#include "Core/Utility/Defines.hpp"
#include "Core/Utility/Image.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/CommandQueue.hpp"
#include "Graphics/D3D12/DescriptorHeap.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Graphics/D3D12/Fence.hpp"
#include "Graphics/D3D12/LinearAllocator.hpp"
#include "Graphics/D3D12/PipelineState.hpp"
#include "Graphics/D3D12/RootSignature.hpp"
#include "Graphics/D3D12/SwapChain.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Interop/Common.h"
#include "Rendering/CascadedShadowMaps.hpp"
#include "Rendering/Components.hpp"
#include "Rendering/Culling.hpp"
#include "Rendering/GpuResourceCache.hpp"
#include "Rendering/RenderPass/BloomPass.hpp"
#include "Rendering/RenderPass/BlurPass.hpp"
#include "Rendering/RenderPass/DeferredLightingPass.hpp"
#include "Rendering/RenderPass/ForwardLightingPass.hpp"
#include "Rendering/RenderPass/FxaaPass.hpp"
#include "Rendering/RenderPass/GBufferPass.hpp"
#include "Rendering/RenderPass/MotionVectorsResolvePass.hpp"
#include "Rendering/RenderPass/SSAOPass.hpp"
#include "Rendering/RenderPass/ShadowPass.hpp"
#include "Rendering/RenderPass/TAAResolvePass.hpp"
#include "Rendering/RenderPass/ToneMapPass.hpp"
#include "Rendering/SkyboxRenderer.hpp"
#include "Rendering/UploadEngine.hpp"
#include "UI/ImGui/ImGuiBackend.hpp"

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace GEngine {

enum class RenderMode : uint8_t {
    Forward,
    Deferred,
};

enum class AntiAliasingMode : uint8_t {
    None,
    Fxaa,
    Taa,
};

struct TaaSettings {
    uint32_t JitterSampleCount{8};
    float BlendFactor{0.1f};
};

struct AntiAliasingSettings {
    AntiAliasingMode Mode{AntiAliasingMode::Fxaa};
    RenderPass::FxaaSettings Fxaa{};
    TaaSettings Taa{};
};

struct RendererSettings {
    RenderMode Mode{RenderMode::Deferred};
    CSM::ShadowSettings Shadows{};
    RenderPass::SSAOSettings SSAO{};
    RenderPass::BloomSettings Bloom{};
    RenderPass::ToneMapSettings ToneMapping{};
    AntiAliasingSettings AntiAliasing{};
};

class Renderer {
  public:
    Renderer(HWND hwnd, uint32_t width, uint32_t height, const DeviceDesc& deviceDesc);

    GE_NO_COPY_NO_MOVE(Renderer)

    void Render(const Scene& scene, AssetManager& assetManager, UI::Overlay* overlay);
    void OnResize(uint32_t width, uint32_t height);
    void Flush();

    [[nodiscard]] std::unique_ptr<UI::ImGuiRendererBackend> CreateUiRendererBackend();
    [[nodiscard]] bool IsDeviceRemoved() const noexcept { return m_Device.IsDeviceRemoved(); }

    [[nodiscard]] RendererSettings& GetSettings() noexcept { return m_Settings; }
    [[nodiscard]] const RendererSettings& GetSettings() const noexcept { return m_Settings; }

    void SetVSync(bool enabled) noexcept { m_SwapChain.SetVSync(enabled); }
    [[nodiscard]] bool IsVSyncEnabled() const noexcept { return m_SwapChain.IsVSyncEnabled(); }

  private:
    struct CameraState {
        DirectX::XMFLOAT4X4 ViewProjection;
        DirectX::XMFLOAT3 Position;
    };

    struct ViewHistory {
        std::optional<CameraState> PreviousCamera;
    };

    struct TransformHistory {
        std::unordered_map<Entity, DirectX::XMFLOAT3X4> CurrentWorlds;
        std::unordered_map<Entity, DirectX::XMFLOAT3X4> PreviousWorlds;
    };

    struct FrameResource {
        explicit FrameResource(Device& device);

        Microsoft::WRL::ComPtr<ID3D12CommandAllocator> CommandAllocator;
        CommandList GraphicsCommandList;
        Buffer SceneInfoConstantBuffer;
        Buffer CascadedShadowMapsDataConstantBuffer;
        Buffer LightDataStructuredBuffer;
        LinearAllocator TransientLinearAllocator;
        uint64_t FenceValue{};
    };
    using FrameResources = std::array<FrameResource, SwapChain::NumFrames>;

    struct RenderLists {
        std::vector<RenderInstance> Instances;
        VisibleItems CameraVisibleItems;
        CascadeVisibility ShadowCascades;

        // Per-frame InstanceData for every view, uploaded as one block.
        std::vector<InstanceData> GpuInstances;
        std::vector<MeshBatch> CameraBatches;
        std::array<std::vector<MeshBatch>, kMaxCascades> CascadeBatches;
    };

    void CreateRenderTargets(uint32_t width, uint32_t height);
    void ResizeShadowMap();

    void UpdateGpuScene(const Scene& scene, AssetManager& assetManager);
    [[nodiscard]] bool IsTAAActive() const noexcept;
    [[nodiscard]] DirectX::XMFLOAT2 ComputeJitterNDC() const;
    void UploadSceneData(const Scene& scene, const CascadedShadowMapsData& cascades, DirectX::XMFLOAT2 jitterNDC,
                         uint32_t instanceDataOffset, FrameResource& frame);
    void GatherRenderInstances(const Scene& scene, std::vector<RenderInstance>& instances);
    void BuildMeshBatches(std::span<const RenderInstance> instances, const VisibleItems& visibleItems,
                          std::vector<MeshBatch>& batches);
    // Returns the element offset of the uploaded instance data within the frame's instance data buffer.
    [[nodiscard]] uint32_t UploadInstanceData(FrameResource& frame);
    void PrepareScene(const Scene& scene, AssetManager& assetManager, FrameResource& frame);

    void RenderShadowMap(FrameResource& frame);
    void RenderForward(FrameResource& frame);
    void RenderDeferred(FrameResource& frame);
    void RenderGBuffer(FrameResource& frame);
    void RenderAmbientOcclusion(FrameResource& frame);
    void RenderDeferredLighting(FrameResource& frame);
    void RenderPostProcessing(FrameResource& frame);
    void ResolveTAA(FrameResource& frame);
    void RenderBloom(FrameResource& frame);
    void ToneMap(FrameResource& frame);
    void RenderToBackBuffer(FrameResource& frame, UI::Overlay* overlay);

    RendererSettings m_Settings{};

    Device m_Device;
    CommandQueue m_CommandQueue;
    Fence m_Fence;
    SwapChain m_SwapChain;
    UploadEngine m_UploadEngine;
    GpuResourceCache m_GpuResources;
    FrameResources m_FrameResources;

    // Render pass resources
    Texture m_HdrTexture{};
    std::array<Texture, 2> m_TAAHistoryTextures{};
    Texture m_BloomTexture{};
    Texture m_LdrTexture{};
    Texture m_PresentTarget{};
    Texture m_AmbientOcclusionTexture{};
    Texture m_BlurredAmbientOcclusionTexture{};
    Texture m_DepthTexture{};
    Texture m_ShadowMapTexture{};
    RenderPass::GBufferTextures m_GBufferTextures{};

    // Render passes
    RenderPass::ShadowPass m_ShadowPass;
    RenderPass::ForwardLightingPass m_ForwardLightingPass;
    RenderPass::GBufferPass m_GBufferPass;
    RenderPass::MotionVectorsResolvePass m_MotionVectorsResolvePass;
    RenderPass::SSAOPass m_SSAOPass;
    RenderPass::BlurPass m_BlurPass;
    RenderPass::DeferredLightingPass m_DeferredLightingPass;
    RenderPass::BloomPass m_BloomPass;
    RenderPass::ToneMapPass m_ToneMapPass;
    RenderPass::FxaaPass m_FxaaPass;
    RenderPass::TAAResolvePass m_TAAResolvePass;

    SkyboxRenderer m_SkyboxRenderer;

    RenderLists m_RenderLists;

    ViewHistory m_ViewHistory;
    TransformHistory m_TransformHistory;

    bool m_TAAHistoryValid{};

    uint64_t m_FrameIndex{};
};

} // namespace GEngine
