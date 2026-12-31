#include "PCH.hpp"

#include "Rendering/Renderer.hpp"

#include "Core/UI/UiOverlay.hpp"
#include "Core/Utility/Math.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Interop/Common.h"
#include "Interop/Light.h"
#include "Interop/Material.h"
#include "Rendering/Culling.hpp"
#include "Rendering/Frustum.hpp"
#include "Scene/AssetManager.hpp"
#include "Scene/Scene.hpp"
#include "UI/ImGui/Backends/D3D12/ImGuiD3D12RendererBackend.hpp"

#include <algorithm>
#include <cstring>
#include <tuple>

namespace GEngine {

using namespace Microsoft::WRL;

namespace {

void WriteDynamicBuffer(const Buffer& buffer, const void* data, const UINT64 size) {
    void* const dst = buffer.Map();
    std::memcpy(dst, data, size);
    buffer.Unmap();
}

[[nodiscard]] constexpr TextureDesc DepthStencilTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = DXGI_FORMAT_D32_FLOAT,
        .Usage = TextureUsage::DepthStencil | TextureUsage::ShaderResource,
        .ClearValue = {.Format = DXGI_FORMAT_D32_FLOAT, .DepthStencil = {.Depth = 1.0f, .Stencil = 0}},
        .InitialState = D3D12_RESOURCE_STATE_DEPTH_WRITE,
    };
}

[[nodiscard]] constexpr TextureDesc GBufferTargetDesc(uint32_t width, uint32_t height,
                                                      const RenderPass::GBufferTargetInfo& target) noexcept {
    const float clear = target.ClearValue;
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = target.Format,
        .Usage = target.Usage,
        .ClearValue = {.Format = target.Format, .Color = {clear, clear, clear, clear}},
        .InitialState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
}

[[nodiscard]] RenderPass::GBufferTextures CreateGBufferTextures(Device& device, uint32_t width, uint32_t height) {
    RenderPass::GBufferTextures textures;
    for (size_t i{}; i < RenderPass::kGBufferTargetCount; ++i)
        textures.Targets[i] = Texture(device, GBufferTargetDesc(width, height, RenderPass::kGBufferTargets[i]));
    return textures;
}

[[nodiscard]] constexpr TextureDesc HdrTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = DXGI_FORMAT_R16G16B16A16_FLOAT,
        .Usage = TextureUsage::ShaderResource | TextureUsage::RenderTarget | TextureUsage::UnorderedAccess,
        .ClearValue = {.Format = DXGI_FORMAT_R16G16B16A16_FLOAT, .Color = {0.4f, 0.6f, 0.9f, 1.0f}},
        .InitialState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
}

[[nodiscard]] constexpr TextureDesc BloomTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = DXGI_FORMAT_R16G16B16A16_FLOAT,
        .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess,
        .InitialState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
}

constexpr uint32_t kAmbientOcclusionScale = 2;

[[nodiscard]] constexpr TextureDesc AmbientOcclusionTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = std::max(1u, width / kAmbientOcclusionScale),
        .Height = std::max(1u, height / kAmbientOcclusionScale),
        .Format = DXGI_FORMAT_R32_FLOAT,
        .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess,
        .InitialState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
}

[[nodiscard]] constexpr TextureDesc LdrTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess,
        .InitialState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
}

[[nodiscard]] constexpr TextureDesc PresentTargetDesc(uint32_t width, uint32_t height) noexcept {
    return TextureDesc{
        .Width = width,
        .Height = height,
        .Format = SwapChain::BackBufferFormat,
        .Usage = TextureUsage::UnorderedAccess,
        .InitialState = D3D12_RESOURCE_STATE_COPY_SOURCE,
    };
}

[[nodiscard]] constexpr TextureDesc ShadowMapTargetDesc(uint32_t size) noexcept {
    return TextureDesc{
        .Width = size,
        .Height = size,
        .DepthOrArraySize = kMaxCascades,
        .Format = DXGI_FORMAT_D32_FLOAT,
        .Usage = TextureUsage::DepthStencil | TextureUsage::ShaderResource,
        .ClearValue = {.Format = DXGI_FORMAT_D32_FLOAT, .DepthStencil = {.Depth = 1.0f, .Stencil = 0}},
        .InitialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
    };
}

constexpr size_t kTransientLinearAllocatorSize = 16 * 1024 * 1024;

template <typename T>
[[nodiscard]] D3D12_GPU_VIRTUAL_ADDRESS UploadConstants(LinearAllocator& allocator, const T& constants) {
    const LinearAllocation allocation = allocator.Allocate(sizeof(T), D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
    std::memcpy(allocation.CpuAddress, &constants, sizeof(T));
    return allocation.GpuAddress;
}

} // namespace

Renderer::FrameResource::FrameResource(Device& device)
    : CommandAllocator(device.CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT)),
      GraphicsCommandList(device, CommandAllocator.Get(), D3D12_COMMAND_LIST_TYPE_DIRECT),
      SceneInfoConstantBuffer(device, {.Size = sizeof(SceneInfo),
                                       .HeapType = D3D12_HEAP_TYPE_UPLOAD,
                                       .MiscFlags = BufferMiscFlags::ConstantBuffer}),
      CascadedShadowMapsDataConstantBuffer(device, {.Size = sizeof(CascadedShadowMapsData),
                                                    .HeapType = D3D12_HEAP_TYPE_UPLOAD,
                                                    .MiscFlags = BufferMiscFlags::ConstantBuffer}),
      LightDataStructuredBuffer(device, {.Size = kMaxLights * sizeof(LightData), .HeapType = D3D12_HEAP_TYPE_UPLOAD}),
      MaterialDataStructuredBuffer(device,
                                   {.Size = kMaxMaterials * sizeof(MaterialData), .HeapType = D3D12_HEAP_TYPE_UPLOAD}),
      TransientLinearAllocator(device, kTransientLinearAllocatorSize) {
    LightDataStructuredBuffer.CreateStructuredBufferSRV(device, kMaxLights, sizeof(LightData));
    MaterialDataStructuredBuffer.CreateStructuredBufferSRV(device, kMaxMaterials, sizeof(MaterialData));
    TransientLinearAllocator.GetBuffer().CreateStructuredBufferSRV(
        device, static_cast<UINT>(kTransientLinearAllocatorSize / sizeof(InstanceData)), sizeof(InstanceData));
}

Renderer::Renderer(HWND hwnd, uint32_t width, uint32_t height, const DeviceDesc& deviceDesc)
    : m_Device(deviceDesc), m_RootSignature(m_Device, "Assets/Shaders/root_signature.cso"),
      m_CommandQueue(m_Device, D3D12_COMMAND_LIST_TYPE_DIRECT), m_Fence(m_Device),
      m_SwapChain(m_Device, hwnd, m_CommandQueue, width, height, SwapChain::NumFrames), m_UploadEngine(m_Device),
      m_GpuResources(m_Device, m_UploadEngine),
      m_FrameResources{FrameResource(m_Device), FrameResource(m_Device), FrameResource(m_Device)},
      m_GPUProfiler(m_Device, m_CommandQueue), m_HdrTexture(Texture(m_Device, HdrTargetDesc(width, height))),
      m_TAAHistoryTextures{Texture(m_Device, HdrTargetDesc(width, height)),
                           Texture(m_Device, HdrTargetDesc(width, height))},
      m_BloomTexture(Texture(m_Device, BloomTargetDesc(width, height))),
      m_LdrTexture(Texture(m_Device, LdrTargetDesc(width, height))),
      m_PresentTarget(Texture(m_Device, PresentTargetDesc(width, height))),
      m_AmbientOcclusionTexture(Texture(m_Device, AmbientOcclusionTargetDesc(width, height))),
      m_BlurredAmbientOcclusionTexture(Texture(m_Device, AmbientOcclusionTargetDesc(width, height))),
      m_DepthTexture(Texture(m_Device, DepthStencilTargetDesc(width, height))),
      m_ShadowMapTexture(Texture(m_Device, ShadowMapTargetDesc(m_Settings.Shadows.MapSize))),
      m_GBufferTextures(CreateGBufferTextures(m_Device, width, height)),
      m_ShadowPass(m_Device, m_ShadowMapTexture.GetDesc().Format),
      m_ForwardLightingPass(m_Device, m_HdrTexture.GetDesc().Format, m_DepthTexture.GetDesc().Format),
      m_GBufferPass(m_Device, m_DepthTexture.GetDesc().Format), m_MotionVectorsResolvePass(m_Device),
      m_SSAOPass(m_Device, m_UploadEngine), m_BlurPass(m_Device), m_DeferredLightingPass(m_Device),
      m_BloomPass(m_Device), m_ToneMapPass(m_Device), m_FxaaPass(m_Device), m_TAAResolvePass(m_Device),
      m_SkyboxRenderer(m_Device, m_UploadEngine, m_HdrTexture.GetDesc().Format, m_DepthTexture.GetDesc().Format) {}

void Renderer::CreateRenderTargets(uint32_t width, uint32_t height) {
    m_DepthTexture.Create(m_Device, DepthStencilTargetDesc(width, height));
    m_HdrTexture.Create(m_Device, HdrTargetDesc(width, height));
    for (Texture& history : m_TAAHistoryTextures)
        history.Create(m_Device, HdrTargetDesc(width, height));
    m_TAAHistoryValid = false;
    m_BloomTexture.Create(m_Device, BloomTargetDesc(width, height));
    m_LdrTexture.Create(m_Device, LdrTargetDesc(width, height));
    m_PresentTarget.Create(m_Device, PresentTargetDesc(width, height));
    m_AmbientOcclusionTexture.Create(m_Device, AmbientOcclusionTargetDesc(width, height));
    m_BlurredAmbientOcclusionTexture.Create(m_Device, AmbientOcclusionTargetDesc(width, height));
    m_GBufferTextures = CreateGBufferTextures(m_Device, width, height);
}

void Renderer::Flush() {
    m_Fence.Flush(m_CommandQueue.GetHandle());
}

std::unique_ptr<UI::ImGuiRendererBackend> Renderer::CreateUiRendererBackend() {
    return std::make_unique<UI::ImGuiD3D12RendererBackend>(m_Device, m_CommandQueue,
                                                           m_Device.GetShaderResourceDescriptorHeap(),
                                                           SwapChain::NumFrames, SwapChain::BackBufferFormat);
}

void Renderer::OnResize(uint32_t width, uint32_t height) {
    width = std::max(1u, width);
    height = std::max(1u, height);

    m_Fence.Flush(m_CommandQueue.GetHandle());
    m_SwapChain.OnResize(width, height);

    CreateRenderTargets(width, height);
}

void Renderer::ResizeShadowMap() {
    Flush();
    m_ShadowMapTexture.Create(m_Device, ShadowMapTargetDesc(m_Settings.Shadows.MapSize));
}

void Renderer::UpdateGpuScene(const Scene& scene, AssetManager& assetManager) {
    bool uploadBatchOpen = false;
    auto openBatch = [&]() {
        if (!uploadBatchOpen) {
            m_UploadEngine.Begin();
            uploadBatchOpen = true;
        }
    };

    for (const auto& [entity, modelComponent] : scene.GetEntityRegistry().View<ModelComponent>()) {
        if (!modelComponent.Model.IsValid())
            continue;

        const std::optional<LoadedModel> model = assetManager.TakeModel(modelComponent.Model);
        if (!model)
            continue;

        openBatch();
        m_GpuResources.StageModel(*model, modelComponent.Model.Id);
    }

    if (uploadBatchOpen)
        m_UploadEngine.Submit();

    m_SkyboxRenderer.Update(scene.GetSkybox());
}

// Motion vectors are only produced by the deferred path.
bool Renderer::IsTAAActive() const noexcept {
    return m_Settings.AntiAliasing.Mode == AntiAliasingMode::Taa && m_Settings.Mode == RenderMode::Deferred;
}

DirectX::XMFLOAT2 Renderer::ComputeJitterNDC() const {
    if (!IsTAAActive())
        return {};

    const uint32_t sampleCount = m_Settings.AntiAliasing.Taa.JitterSampleCount;
    const uint32_t haltonIndex = static_cast<uint32_t>(m_FrameIndex % sampleCount) + 1;
    const float jitterX = Halton(haltonIndex, 2) - 0.5f;
    const float jitterY = Halton(haltonIndex, 3) - 0.5f;
    return {
        2.0f * jitterX / static_cast<float>(m_SwapChain.GetWidth()),
        -2.0f * jitterY / static_cast<float>(m_SwapChain.GetHeight()),
    };
}

void Renderer::UploadSceneData(const Scene& scene, const CascadedShadowMapsData& cascades,
                               const DirectX::XMFLOAT2 jitterNDC, const uint32_t instanceDataOffset,
                               FrameResource& frame) {
    const Camera& camera = scene.GetActiveCamera();
    const DirectX::XMMATRIX view = camera.GetViewMatrix();
    const DirectX::XMMATRIX jitteredProjection = camera.GetJitteredProjectionMatrix(jitterNDC);
    const DirectX::XMMATRIX jitteredViewProjection = DirectX::XMMatrixMultiply(view, jitteredProjection);

    SceneInfo sceneInfo{
        .cameraPosition = camera.GetPosition(),
        .cameraForward = camera.GetForward(),
    };
    DirectX::XMStoreFloat4x4(&sceneInfo.view, view);
    DirectX::XMStoreFloat4x4(&sceneInfo.jitteredProjection, jitteredProjection);
    DirectX::XMStoreFloat4x4(&sceneInfo.jitteredViewProjection, jitteredViewProjection);
    DirectX::XMStoreFloat4x4(&sceneInfo.inverseJitteredViewProjection,
                             DirectX::XMMatrixInverse(nullptr, jitteredViewProjection));
    DirectX::XMStoreFloat4x4(&sceneInfo.inverseJitteredProjection,
                             DirectX::XMMatrixInverse(nullptr, jitteredProjection));
    DirectX::XMStoreFloat4x4(&sceneInfo.viewProjection, camera.GetViewProjectionMatrix());
    const CameraState currentCamera{sceneInfo.viewProjection, sceneInfo.cameraPosition};
    const CameraState previousCamera = m_ViewHistory.PreviousCamera.value_or(currentCamera);
    sceneInfo.previousViewProjection = previousCamera.ViewProjection;
    sceneInfo.previousCameraPosition = previousCamera.Position;
    m_ViewHistory.PreviousCamera = currentCamera;

    sceneInfo.screenResolution.x = m_SwapChain.GetWidth();
    sceneInfo.screenResolution.y = m_SwapChain.GetHeight();
    sceneInfo.jitterNDC = jitterNDC;
    sceneInfo.irradianceIndex = m_SkyboxRenderer.GetIrradianceSrvIndex();
    sceneInfo.prefilteredEnvMapIndex = m_SkyboxRenderer.GetPrefilteredEnvMapSRVIndex();
    sceneInfo.brdfLUTIndex = m_SkyboxRenderer.GetBRDFLUTSRVIndex();
    const std::vector<LightData> lightData = scene.GetLightData();
    const std::span<const MaterialData> materialData = m_GpuResources.GetMaterials();

    WriteDynamicBuffer(frame.LightDataStructuredBuffer, lightData.data(), lightData.size() * sizeof(LightData));
    sceneInfo.lightCount = static_cast<uint32_t>(lightData.size());
    sceneInfo.lightIndex = frame.LightDataStructuredBuffer.GetSrvIndex();
    sceneInfo.instanceDataIndex = frame.TransientLinearAllocator.GetBuffer().GetSrvIndex();
    sceneInfo.instanceDataOffset = instanceDataOffset;

    WriteDynamicBuffer(frame.MaterialDataStructuredBuffer, materialData.data(), materialData.size_bytes());
    sceneInfo.materialDataIndex = frame.MaterialDataStructuredBuffer.GetSrvIndex();

    WriteDynamicBuffer(frame.SceneInfoConstantBuffer, &sceneInfo, sizeof(sceneInfo));
    WriteDynamicBuffer(frame.CascadedShadowMapsDataConstantBuffer, &cascades, sizeof(cascades));
}

void Renderer::GatherRenderInstances(const Scene& scene, std::vector<RenderInstance>& instances) {
    instances.clear();
    std::swap(m_TransformHistory.PreviousWorlds, m_TransformHistory.CurrentWorlds);
    m_TransformHistory.CurrentWorlds.clear();
    for (const auto& [entity, modelComponent] : scene.GetEntityRegistry().View<ModelComponent>()) {
        if (!modelComponent.Model.IsValid())
            continue;

        const GpuModel* gpuModel = m_GpuResources.FindModel(modelComponent.Model.Id);
        if (!gpuModel)
            continue;

        const Transform* transform = scene.GetEntityRegistry().GetComponent<Transform>(entity);
        const DirectX::XMMATRIX worldMatrix = transform ? transform->GetMatrix() : DirectX::XMMatrixIdentity();
        const DirectX::XMMATRIX normalMatrix =
            DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, worldMatrix));

        DirectX::XMFLOAT3X4 world;
        DirectX::XMFLOAT3X4 normal;
        DirectX::XMStoreFloat3x4(&world, worldMatrix);
        DirectX::XMStoreFloat3x4(&normal, normalMatrix);

        const auto previousIt = m_TransformHistory.PreviousWorlds.find(entity);
        const DirectX::XMFLOAT3X4 previousWorld =
            previousIt != m_TransformHistory.PreviousWorlds.end() ? previousIt->second : world;
        m_TransformHistory.CurrentWorlds.emplace(entity, world);

        for (const GpuMesh& mesh : gpuModel->Meshes) {
            DirectX::BoundingBox worldBounds;
            mesh.Geometry.BoundingBox.Transform(worldBounds, worldMatrix);

            instances.push_back({
                .Mesh = &mesh.Geometry,
                .MaterialIndex = mesh.MaterialIndex,
                .AlphaTested = mesh.AlphaTested,
                .World = world,
                .Normal = normal,
                .PreviousWorld = previousWorld,
                .BoundingBox = worldBounds,
                .ShadowCaster = modelComponent.ShadowCaster,
            });
        }
    }
}

void Renderer::BuildMeshBatches(std::span<const RenderInstance> instances, const VisibleItems& visibleItems,
                                std::vector<MeshBatch>& batches) {
    batches.clear();

    std::vector<uint32_t> order(visibleItems.Indices.begin(), visibleItems.Indices.end());
    const auto batchKey = [&instances](const uint32_t index) {
        const RenderInstance& instance = instances[index];
        return std::tuple{instance.AlphaTested, instance.Mesh, instance.MaterialIndex};
    };
    std::ranges::stable_sort(order, {}, batchKey);

    std::vector<InstanceData>& gpuInstances = m_RenderLists.GpuInstances;
    for (size_t i{}; i < order.size(); ++i) {
        const RenderInstance& instance = instances[order[i]];
        if (i == 0 || batchKey(order[i]) != batchKey(order[i - 1])) {
            batches.push_back({
                .Mesh = instance.Mesh,
                .MaterialIndex = instance.MaterialIndex,
                .AlphaTested = instance.AlphaTested,
                .InstanceStart = static_cast<uint32_t>(gpuInstances.size()),
                .InstanceCount = 0,
            });
        }
        gpuInstances.push_back(
            {.world = instance.World, .normal = instance.Normal, .previousWorld = instance.PreviousWorld});
        ++batches.back().InstanceCount;
    }
}

uint32_t Renderer::UploadInstanceData(FrameResource& frame) {
    const std::vector<InstanceData>& gpuInstances = m_RenderLists.GpuInstances;
    if (gpuInstances.empty())
        return 0;

    const size_t size = gpuInstances.size() * sizeof(InstanceData);
    const LinearAllocation allocation = frame.TransientLinearAllocator.Allocate(size, sizeof(InstanceData));
    std::memcpy(allocation.CpuAddress, gpuInstances.data(), size);
    return static_cast<uint32_t>(allocation.Offset / sizeof(InstanceData));
}

void Renderer::PrepareScene(const Scene& scene, AssetManager& assetManager, FrameResource& frame) {
    const CascadedShadowMapsData cascades =
        CSM::BuildCascadedShadowMapsData(scene.GetActiveCamera(), scene.GetDirectionalLight(), m_Settings.Shadows);
    const DirectX::XMFLOAT2 jitterNDC = ComputeJitterNDC();

    UpdateGpuScene(scene, assetManager);

    GatherRenderInstances(scene, m_RenderLists.Instances);

    CullView(m_RenderLists.Instances, Frustum::FromViewProjection(scene.GetActiveCamera().GetViewProjectionMatrix()),
             m_RenderLists.CameraVisibleItems);
    CullShadowCascades(m_RenderLists.Instances, cascades, m_RenderLists.ShadowCascades);

    m_RenderLists.GpuInstances.clear();
    BuildMeshBatches(m_RenderLists.Instances, m_RenderLists.CameraVisibleItems, m_RenderLists.CameraBatches);
    for (uint32_t cascadeIndex{}; cascadeIndex < m_RenderLists.ShadowCascades.Count; ++cascadeIndex) {
        BuildMeshBatches(m_RenderLists.Instances, m_RenderLists.ShadowCascades.Cascades[cascadeIndex],
                         m_RenderLists.CascadeBatches[cascadeIndex]);
    }
    const uint32_t instanceDataOffset = UploadInstanceData(frame);
    UploadSceneData(scene, cascades, jitterNDC, instanceDataOffset, frame);
}

void Renderer::RenderShadowMap(FrameResource& frame) {
    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Shadow map");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    const std::span<const std::vector<MeshBatch>> cascadeBatches{m_RenderLists.CascadeBatches.data(),
                                                                 m_RenderLists.ShadowCascades.Count};

    TransitionResource(cmdList, m_ShadowMapTexture.GetResource(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_DEPTH_WRITE);

    const RenderPass::ShadowInputs inputs{
        .ShadowMap = m_ShadowMapTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .CascadedShadowMapsDataCB = frame.CascadedShadowMapsDataConstantBuffer,
        .CascadeBatches = cascadeBatches,
    };
    m_ShadowPass.Render(frame.GraphicsCommandList, inputs);
}

void Renderer::RenderForward(FrameResource& frame) {
    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Forward lighting");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    TransitionResource(cmdList, m_ShadowMapTexture.GetResource(), D3D12_RESOURCE_STATE_DEPTH_WRITE,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    TransitionResource(cmdList, m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_RENDER_TARGET);
    const RenderPass::ForwardLightingInputs inputs{
        .ShadowMap = m_ShadowMapTexture,
        .Color = m_HdrTexture,
        .Depth = m_DepthTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .CascadedShadowMapsDataCB = frame.CascadedShadowMapsDataConstantBuffer,
        .Batches = m_RenderLists.CameraBatches,
    };
    m_ForwardLightingPass.Render(frame.GraphicsCommandList, inputs);
}

void Renderer::RenderDeferred(FrameResource& frame) {
    RenderGBuffer(frame);
    RenderAmbientOcclusion(frame);
    RenderDeferredLighting(frame);
}

void Renderer::RenderGBuffer(FrameResource& frame) {
    using RenderPass::GBufferTarget;
    using Barrier = CD3DX12_RESOURCE_BARRIER;

    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "G-buffer");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();
    ID3D12Resource* const albedo = m_GBufferTextures[GBufferTarget::Albedo].GetResource();
    ID3D12Resource* const normal = m_GBufferTextures[GBufferTarget::Normal].GetResource();
    ID3D12Resource* const roughnessMetallic = m_GBufferTextures[GBufferTarget::RoughnessMetallic].GetResource();
    const Texture& motionVectors = m_GBufferTextures[GBufferTarget::MotionVectors];

    const Barrier beforeGBuffer[]{
        Barrier::Transition(albedo, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET),
        Barrier::Transition(normal, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET),
        Barrier::Transition(roughnessMetallic, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                            D3D12_RESOURCE_STATE_RENDER_TARGET),
        Barrier::Transition(motionVectors.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                            D3D12_RESOURCE_STATE_RENDER_TARGET),
    };
    cmdList->ResourceBarrier(static_cast<UINT>(std::size(beforeGBuffer)), beforeGBuffer);

    const RenderPass::GBufferInputs gBufferInputs{
        .GBuffer = m_GBufferTextures,
        .Depth = m_DepthTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .Batches = m_RenderLists.CameraBatches,
    };
    m_GBufferPass.Render(frame.GraphicsCommandList, gBufferInputs);

    const Barrier afterGBuffer[]{
        Barrier::Transition(albedo, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        Barrier::Transition(normal, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        Barrier::Transition(roughnessMetallic, D3D12_RESOURCE_STATE_RENDER_TARGET,
                            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        Barrier::Transition(motionVectors.GetResource(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                            D3D12_RESOURCE_STATE_UNORDERED_ACCESS),
        Barrier::Transition(m_DepthTexture.GetResource(), D3D12_RESOURCE_STATE_DEPTH_WRITE,
                            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
    };
    cmdList->ResourceBarrier(static_cast<UINT>(std::size(afterGBuffer)), afterGBuffer);

    const GPUProfiler::Scope motionVectorsScope(m_GPUProfiler, frame.GraphicsCommandList, "Motion vectors resolve");
    const RenderPass::MotionVectorsResolveInputs motionVectorsInputs{
        .Depth = m_DepthTexture,
        .MotionVectors = motionVectors,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
    };
    m_MotionVectorsResolvePass.Dispatch(frame.GraphicsCommandList, motionVectorsInputs);

    TransitionResource(cmdList, motionVectors.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
}

void Renderer::RenderAmbientOcclusion(FrameResource& frame) {
    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Ambient occlusion");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    TransitionResource(cmdList, m_AmbientOcclusionTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    const RenderPass::SSAOInputs ssaoInputs{
        .Normal = m_GBufferTextures[RenderPass::GBufferTarget::Normal],
        .Depth = m_DepthTexture,
        .Output = m_AmbientOcclusionTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
    };
    m_SSAOPass.Dispatch(frame.GraphicsCommandList, ssaoInputs, m_Settings.SSAO);
    TransitionResource(cmdList, m_AmbientOcclusionTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    const GPUProfiler::Scope blurScope(m_GPUProfiler, frame.GraphicsCommandList, "Blur");
    const D3D12_GPU_VIRTUAL_ADDRESS blurWeights =
        UploadConstants(frame.TransientLinearAllocator, m_Settings.SSAO.Blur.GetWeights());

    TransitionResource(cmdList, m_BlurredAmbientOcclusionTexture.GetResource(),
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    const RenderPass::BlurInputs horizontalInputs{
        .Input = m_AmbientOcclusionTexture,
        .Output = m_BlurredAmbientOcclusionTexture,
        .BlurWeights = blurWeights,
        .Horizontal = true,
    };
    m_BlurPass.Dispatch(frame.GraphicsCommandList, horizontalInputs, m_Settings.SSAO.Blur);
    TransitionResource(cmdList, m_BlurredAmbientOcclusionTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    TransitionResource(cmdList, m_AmbientOcclusionTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    const RenderPass::BlurInputs verticalInputs{
        .Input = m_BlurredAmbientOcclusionTexture,
        .Output = m_AmbientOcclusionTexture,
        .BlurWeights = blurWeights,
        .Horizontal = false,
    };
    m_BlurPass.Dispatch(frame.GraphicsCommandList, verticalInputs, m_Settings.SSAO.Blur);
    TransitionResource(cmdList, m_AmbientOcclusionTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
}

void Renderer::RenderDeferredLighting(FrameResource& frame) {
    using RenderPass::GBufferTarget;
    using Barrier = CD3DX12_RESOURCE_BARRIER;

    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Deferred lighting");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    const Barrier beforeLighting[]{
        Barrier::Transition(m_ShadowMapTexture.GetResource(), D3D12_RESOURCE_STATE_DEPTH_WRITE,
                            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        Barrier::Transition(m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                            D3D12_RESOURCE_STATE_UNORDERED_ACCESS),
    };
    cmdList->ResourceBarrier(static_cast<UINT>(std::size(beforeLighting)), beforeLighting);

    const RenderPass::DeferredLightingInputs inputs{
        .Albedo = m_GBufferTextures[GBufferTarget::Albedo],
        .Normal = m_GBufferTextures[GBufferTarget::Normal],
        .RoughnessMetallic = m_GBufferTextures[GBufferTarget::RoughnessMetallic],
        .AmbientOcclusion = m_AmbientOcclusionTexture,
        .Depth = m_DepthTexture,
        .ShadowMap = m_ShadowMapTexture,
        .Output = m_HdrTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .CascadedShadowMapsDataCB = frame.CascadedShadowMapsDataConstantBuffer,
    };
    m_DeferredLightingPass.Dispatch(frame.GraphicsCommandList, inputs);

    TransitionResource(cmdList, m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_RENDER_TARGET);
    TransitionResource(cmdList, m_DepthTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_DEPTH_WRITE);
    TransitionResource(cmdList, m_ShadowMapTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void Renderer::RenderPostProcessing(FrameResource& frame) {
    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    TransitionResource(cmdList, m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    if (IsTAAActive())
        ResolveTAA(frame);
    else
        m_TAAHistoryValid = false;

    RenderBloom(frame);
    ToneMap(frame);
}

void Renderer::ResolveTAA(FrameResource& frame) {
    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "TAA");

    using Barrier = CD3DX12_RESOURCE_BARRIER;

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    const size_t currentHistoryIndex = m_FrameIndex & 1;
    const Texture& previousHistory = m_TAAHistoryTextures[currentHistoryIndex ^ 1];
    const Texture& currentHistory = m_TAAHistoryTextures[currentHistoryIndex];

    TransitionResource(cmdList, currentHistory.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    const RenderPass::TAAResolveInputs inputs{
        .Current = m_HdrTexture,
        .History = previousHistory,
        .MotionVectors = m_GBufferTextures[RenderPass::GBufferTarget::MotionVectors],
        .Output = currentHistory,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .HistoryValid = m_TAAHistoryValid,
    };
    m_TAAResolvePass.Dispatch(frame.GraphicsCommandList, inputs, m_Settings.AntiAliasing.Taa);
    m_TAAHistoryValid = true;

    const Barrier beforeCopy[]{
        Barrier::Transition(currentHistory.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                            D3D12_RESOURCE_STATE_COPY_SOURCE),
        Barrier::Transition(m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                            D3D12_RESOURCE_STATE_COPY_DEST),
    };
    cmdList->ResourceBarrier(static_cast<UINT>(std::size(beforeCopy)), beforeCopy);

    cmdList->CopyResource(m_HdrTexture.GetResource(), currentHistory.GetResource());

    const Barrier afterCopy[]{
        Barrier::Transition(currentHistory.GetResource(), D3D12_RESOURCE_STATE_COPY_SOURCE,
                            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        Barrier::Transition(m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_COPY_DEST,
                            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
    };
    cmdList->ResourceBarrier(static_cast<UINT>(std::size(afterCopy)), afterCopy);
}

void Renderer::RenderBloom(FrameResource& frame) {
    const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Bloom");

    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    TransitionResource(cmdList, m_BloomTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    const D3D12_GPU_VIRTUAL_ADDRESS blurWeights =
        UploadConstants(frame.TransientLinearAllocator, m_Settings.Bloom.Blur.GetWeights());

    // Bloom horizontal pass, writing to the bloom texture
    const RenderPass::BloomInputs horizontalInputs{
        .Input = m_HdrTexture,
        .Output = m_BloomTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .BlurWeights = blurWeights,
        .Horizontal = true,
    };
    m_BloomPass.Dispatch(frame.GraphicsCommandList, horizontalInputs, m_Settings.Bloom);

    TransitionResource(cmdList, m_BloomTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    TransitionResource(cmdList, m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    // Bloom vertical pass, writing directly to the HDR texture
    const RenderPass::BloomInputs verticalInputs{
        .Input = m_BloomTexture,
        .Output = m_HdrTexture,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
        .BlurWeights = blurWeights,
        .Horizontal = false,
    };
    m_BloomPass.Dispatch(frame.GraphicsCommandList, verticalInputs, m_Settings.Bloom);

    TransitionResource(cmdList, m_HdrTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
}

void Renderer::ToneMap(FrameResource& frame) {
    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();

    TransitionResource(cmdList, m_PresentTarget.GetResource(), D3D12_RESOURCE_STATE_COPY_SOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    const bool fxaaEnabled = m_Settings.AntiAliasing.Mode == AntiAliasingMode::Fxaa;
    if (fxaaEnabled) {
        TransitionResource(cmdList, m_LdrTexture.GetResource(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                           D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }

    const Texture& toneMapTarget = fxaaEnabled ? m_LdrTexture : m_PresentTarget;
    const RenderPass::ToneMapInputs toneMapInputs{
        .Input = m_HdrTexture,
        .Output = toneMapTarget,
        .SceneInfoCB = frame.SceneInfoConstantBuffer,
    };
    {
        const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Tone mapping");
        m_ToneMapPass.Dispatch(frame.GraphicsCommandList, toneMapInputs, m_Settings.ToneMapping);
    }

    if (fxaaEnabled) {
        const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "FXAA");

        TransitionResource(cmdList, m_LdrTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                           D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

        const RenderPass::FxaaInputs fxaaInputs{
            .Input = m_LdrTexture,
            .Output = m_PresentTarget,
            .SceneInfoCB = frame.SceneInfoConstantBuffer,
        };
        m_FxaaPass.Dispatch(frame.GraphicsCommandList, fxaaInputs, m_Settings.AntiAliasing.Fxaa);
    }
}

void Renderer::RenderToBackBuffer(FrameResource& frame, UI::Overlay* overlay) {
    ID3D12GraphicsCommandList4* const cmdList = frame.GraphicsCommandList.GetHandle();
    Texture& backBuffer = m_SwapChain.GetCurrentBackBuffer();

    TransitionResource(cmdList, m_PresentTarget.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_COPY_SOURCE);
    TransitionResource(cmdList, backBuffer.GetResource(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_DEST);
    {
        const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Copy to back buffer");
        cmdList->CopyResource(backBuffer.GetResource(), m_PresentTarget.GetResource());
    }

    TransitionResource(cmdList, backBuffer.GetResource(), D3D12_RESOURCE_STATE_COPY_DEST,
                       D3D12_RESOURCE_STATE_RENDER_TARGET);
    if (overlay) {
        const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "UI");
        const D3D12_CPU_DESCRIPTOR_HANDLE rtv = backBuffer.GetRtvHandle();
        cmdList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        overlay->Render(cmdList);
    }
    TransitionResource(cmdList, backBuffer.GetResource(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                       D3D12_RESOURCE_STATE_PRESENT);
}

void Renderer::Render(const Scene& scene, AssetManager& assetManager, UI::Overlay* overlay) {
    if (m_ShadowMapTexture.GetDesc().Width != m_Settings.Shadows.MapSize)
        ResizeShadowMap();

    const uint32_t frameResourceIndex = m_SwapChain.GetCurrentBackBufferIndex();
    FrameResource& frame{m_FrameResources[frameResourceIndex]};

    m_Fence.WaitForValue(frame.FenceValue);

    frame.GraphicsCommandList.Reset(frame.CommandAllocator.Get());
    frame.TransientLinearAllocator.Reset();
    m_GPUProfiler.BeginFrame(frame.GraphicsCommandList, frameResourceIndex);

    PrepareScene(scene, assetManager, frame);

    m_Device.SetDescriptorHeaps(frame.GraphicsCommandList);

    auto* cmdList = frame.GraphicsCommandList.GetHandle();
    cmdList->SetGraphicsRootSignature(m_RootSignature.Get());
    cmdList->SetComputeRootSignature(m_RootSignature.Get());

    m_SkyboxRenderer.BakeEnvironmentMaps(frame.GraphicsCommandList);

    RenderShadowMap(frame);

    if (m_Settings.Mode == RenderMode::Forward)
        RenderForward(frame);
    else
        RenderDeferred(frame);

    {
        const GPUProfiler::Scope scope(m_GPUProfiler, frame.GraphicsCommandList, "Skybox");
        m_SkyboxRenderer.Render(frame.GraphicsCommandList, m_HdrTexture, m_DepthTexture, frame.SceneInfoConstantBuffer);
    }

    RenderPostProcessing(frame);
    RenderToBackBuffer(frame, overlay);

    m_GPUProfiler.EndFrame(frame.GraphicsCommandList);
    frame.GraphicsCommandList.Close();
    ID3D12CommandList* const ppCommandLists[]{frame.GraphicsCommandList.GetHandle()};
    m_CommandQueue.ExecuteCommandLists(ppCommandLists);

    m_SwapChain.Present();
    m_Device.LogDebugMessages();

    frame.FenceValue = m_Fence.Signal(m_CommandQueue.GetHandle());
    ++m_FrameIndex;
}

} // namespace GEngine
