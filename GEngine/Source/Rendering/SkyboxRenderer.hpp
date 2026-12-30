#pragma once

#include "Core/Utility/Defines.hpp"
#include "Graphics/D3D12/Buffer.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Rendering/Components.hpp"
#include "Rendering/RenderPass/BRDFLUTPass.hpp"
#include "Rendering/RenderPass/CubeMapBakePass.hpp"
#include "Rendering/RenderPass/GenerateMipsPass.hpp"
#include "Rendering/RenderPass/PrefilterEnvMapPass.hpp"
#include "Rendering/RenderPass/SkyboxPass.hpp"

#include <filesystem>

namespace GEngine {

class CommandList;
class Device;
class GpuResourceCache;
class UploadEngine;
struct Skybox;

class SkyboxRenderer {
  public:
    SkyboxRenderer(Device& device, UploadEngine& uploadEngine, GpuResourceCache& resources, DXGI_FORMAT colorFormat,
                   DXGI_FORMAT depthFormat);

    GE_NO_COPY_NO_MOVE(SkyboxRenderer)

    void Update(const Skybox& skybox);

    void BakeEnvironmentMaps(CommandList& commandList);

    void Render(CommandList& commandList, const Texture& colorTarget, const Texture& depthTarget,
                const Buffer& sceneInfoCB);

    [[nodiscard]] uint32_t GetIrradianceSrvIndex() const noexcept;
    [[nodiscard]] uint32_t GetPrefilteredEnvMapSRVIndex() const noexcept;
    [[nodiscard]] uint32_t GetBRDFLUTSRVIndex() const noexcept;

  private:
    void BakeBRDFLUT(CommandList& commandList);

    Device& m_Device;
    UploadEngine& m_UploadEngine;
    GpuResourceCache& m_Resources;

    RenderPass::CubeMapBakePass m_CubeMapBakePass;
    RenderPass::GenerateMipsPass m_GenerateMipsPass;
    RenderPass::PrefilterEnvMapPass m_PrefilterEnvMapPass;
    RenderPass::BRDFLUTPass m_BRDFLUTPass;
    RenderPass::SkyboxPass m_SkyboxPass;

    Buffer m_CubeFaceCameraCB;
    MeshGPU m_CubeMesh;

    Texture m_BRDFLUTTexture;
    bool m_BRDFLUTBaked{false};

    Texture m_PanoramaTexture;
    Texture m_CubeMapTexture;
    Texture m_IrradianceTexture;
    Texture m_PrefilteredEnvMapTexture;
    std::filesystem::path m_Path{};
    bool m_NeedsBake{false};
};

} // namespace GEngine
