#include "PCH.hpp"

#include "Rendering/SkyboxRenderer.hpp"

#include "Core/Utility/Image.hpp"
#include "Graphics/D3D12/CommandList.hpp"
#include "Graphics/D3D12/D3D12Common.hpp"
#include "Graphics/D3D12/Device.hpp"
#include "Interop/CubeMapBake.h"
#include "Interop/PrefilterEnvMap.h"
#include "Rendering/GpuResourceCache.hpp"
#include "Rendering/MeshFactory.hpp"
#include "Rendering/UploadEngine.hpp"
#include "Scene/Skybox.hpp"

#include <bit>
#include <cstring>
#include <expected>

namespace GEngine {

namespace {

constexpr DirectX::XMFLOAT3 kCubeMapFaceDirections[kCubeFaceCount] = {
    {1.0f, 0.0f, 0.0f},  {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
    {0.0f, -1.0f, 0.0f}, {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, -1.0f},
};

constexpr DirectX::XMFLOAT3 kCubeMapFaceUpVectors[kCubeFaceCount] = {
    {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -1.0f},
    {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
};

constexpr DXGI_FORMAT kSkyboxCubeMapFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
constexpr uint32_t kIrradianceSize = 32;

constexpr uint32_t kPrefilteredEnvMapSize = 128;
constexpr uint32_t kBRDFLUTSize = 128;

[[nodiscard]] CubeFaceCameraData BuildCubeFaceCameras() {
    CubeFaceCameraData cameraData{};

    const float fovY = DirectX::XMConvertToRadians(90.0f);
    for (uint32_t i{}; i < std::size(kCubeMapFaceDirections); ++i) {
        const DirectX::XMMATRIX view =
            DirectX::XMMatrixLookToLH(DirectX::XMVectorZero(), DirectX::XMLoadFloat3(&kCubeMapFaceDirections[i]),
                                      DirectX::XMLoadFloat3(&kCubeMapFaceUpVectors[i]));
        const DirectX::XMMATRIX projection = DirectX::XMMatrixPerspectiveFovLH(fovY, 1.0f, 0.01f, 100.0f);
        DirectX::XMStoreFloat4x4(&cameraData.ViewProjection[i], DirectX::XMMatrixMultiply(view, projection));
    }

    return cameraData;
}

void TransitionResource(ID3D12GraphicsCommandList4* cmdList, ID3D12Resource* resource,
                        const D3D12_RESOURCE_STATES before, const D3D12_RESOURCE_STATES after) {
    const CD3DX12_RESOURCE_BARRIER barrier{CD3DX12_RESOURCE_BARRIER::Transition(resource, before, after)};
    cmdList->ResourceBarrier(1, &barrier);
}

void TransitionMip(ID3D12GraphicsCommandList4* cmdList, ID3D12Resource* resource, UINT mip, UINT mipCount,
                   D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    std::array<CD3DX12_RESOURCE_BARRIER, kCubeFaceCount> barriers;
    for (UINT face{}; face < barriers.size(); ++face) {
        const UINT subresource = D3D12CalcSubresource(mip, face, 0, mipCount, kCubeFaceCount);
        barriers[face] = CD3DX12_RESOURCE_BARRIER::Transition(resource, before, after, subresource);
    }
    cmdList->ResourceBarrier(static_cast<UINT>(barriers.size()), barriers.data());
}

} // namespace

SkyboxRenderer::SkyboxRenderer(Device& device, UploadEngine& uploadEngine, GpuResourceCache& resources,
                               const DXGI_FORMAT colorFormat, const DXGI_FORMAT depthFormat)
    : m_Device(device), m_UploadEngine(uploadEngine), m_Resources(resources),
      m_CubeMapBakePass(device, kSkyboxCubeMapFormat), m_GenerateMipsPass(device), m_PrefilterEnvMapPass(device),
      m_BRDFLUTPass(device), m_SkyboxPass(device, colorFormat, depthFormat),
      m_CubeFaceCameraCB(device, BufferDesc{.Size = sizeof(CubeFaceCameraData),
                                            .HeapType = D3D12_HEAP_TYPE_UPLOAD,
                                            .MiscFlags = BufferMiscFlags::ConstantBuffer}),
      m_BRDFLUTTexture(device, TextureDesc{.Width = kBRDFLUTSize,
                                           .Height = kBRDFLUTSize,
                                           .Format = DXGI_FORMAT_R16G16_FLOAT,
                                           .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess,
                                           .InitialState = D3D12_RESOURCE_STATE_UNORDERED_ACCESS}) {
    m_UploadEngine.Begin();
    m_CubeMesh = m_Resources.StageMesh(MeshFactory::Cube());
    m_UploadEngine.Submit();

    const CubeFaceCameraData cameraData = BuildCubeFaceCameras();
    void* const dst = m_CubeFaceCameraCB.Map();
    std::memcpy(dst, &cameraData, sizeof(cameraData));
    m_CubeFaceCameraCB.Unmap();
}

void SkyboxRenderer::Update(const Skybox& skybox) {
    if (m_Path == skybox.Path)
        return;

    m_Path = skybox.Path;

    const std::expected<Image, std::string> panorama = Image::Load(skybox.Path, false);
    if (!panorama) {
        GE_CORE_WARN("{}", panorama.error());
        return;
    }

    m_UploadEngine.Begin();

    TextureDesc panoramaDesc{.Width = panorama->GetWidth(),
                             .Height = panorama->GetHeight(),
                             .Format = panorama->GetFormat(),
                             .Usage = TextureUsage::ShaderResource};
    m_PanoramaTexture.Create(m_Device, panoramaDesc);
    const SubresourceData data{panorama->GetData().data()};
    m_UploadEngine.UploadTexture(m_PanoramaTexture, {&data, 1});

    const uint32_t cubeMapSize = panorama->GetHeight();
    const TextureDesc cubeMapDesc{
        .Width = cubeMapSize,
        .Height = cubeMapSize,
        .DepthOrArraySize = kCubeFaceCount,
        .MipCount = static_cast<uint16_t>(std::bit_width(cubeMapSize)),
        .Format = kSkyboxCubeMapFormat,
        .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess | TextureUsage::RenderTarget,
        .IsCubeMap = true,
        .ClearValue = {.Format = kSkyboxCubeMapFormat, .Color = {0.0f, 0.0f, 0.0f, 1.0f}},
        .InitialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
    m_CubeMapTexture.Create(m_Device, cubeMapDesc);

    const TextureDesc irradianceDesc{
        .Width = kIrradianceSize,
        .Height = kIrradianceSize,
        .DepthOrArraySize = kCubeFaceCount,
        .Format = kSkyboxCubeMapFormat,
        .Usage = TextureUsage::ShaderResource | TextureUsage::RenderTarget,
        .IsCubeMap = true,
        .ClearValue = {.Format = kSkyboxCubeMapFormat, .Color = {0.0f, 0.0f, 0.0f, 1.0f}},
        .InitialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
    m_IrradianceTexture.Create(m_Device, irradianceDesc);

    const TextureDesc prefilteredEnvMapDesc{
        .Width = kPrefilteredEnvMapSize,
        .Height = kPrefilteredEnvMapSize,
        .DepthOrArraySize = kCubeFaceCount,
        .MipCount = kPrefilteredEnvMapMipCount,
        .Format = kSkyboxCubeMapFormat,
        .Usage = TextureUsage::ShaderResource | TextureUsage::UnorderedAccess,
        .IsCubeMap = true,
        .InitialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
    };
    m_PrefilteredEnvMapTexture.Create(m_Device, prefilteredEnvMapDesc);

    m_NeedsBake = true;

    m_UploadEngine.Submit();
}

void SkyboxRenderer::BakeBRDFLUT(CommandList& commandList) {
    if (m_BRDFLUTBaked)
        return;

    m_BRDFLUTPass.Dispatch(commandList, m_BRDFLUTTexture.GetUavIndex(), kBRDFLUTSize);
    TransitionResource(commandList.GetHandle(), m_BRDFLUTTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    m_BRDFLUTBaked = true;
}

void SkyboxRenderer::BakeEnvironmentMaps(CommandList& commandList) {
    BakeBRDFLUT(commandList);

    if (!m_NeedsBake)
        return;

    auto* cmdList = commandList.GetHandle();

    // Equirectangular panorama -> cube map
    TransitionResource(cmdList, m_CubeMapTexture.GetResource(),
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_RENDER_TARGET);
    m_CubeMapBakePass.EquirectangularToCube(commandList, m_CubeMapTexture, m_PanoramaTexture.GetSrvIndex(),
                                            m_CubeFaceCameraCB, m_CubeMesh);

    // Cube map mips
    TransitionResource(cmdList, m_CubeMapTexture.GetResource(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    const uint16_t mipCount = m_CubeMapTexture.GetDesc().MipCount;
    for (uint16_t mip{1u}; mip < mipCount; ++mip) {
        TransitionMip(cmdList, m_CubeMapTexture.GetResource(), mip, mipCount,
                      D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                      D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        m_GenerateMipsPass.Dispatch(commandList, m_CubeMapTexture.GetCubeFacesSRVIndex(),
                                    m_CubeMapTexture.GetUavIndex(mip), m_CubeMapTexture.GetDesc().Width >> mip,
                                    mip - 1);
        TransitionMip(cmdList, m_CubeMapTexture.GetResource(), mip, mipCount, D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                      D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    }

    // Cube map -> diffuse irradiance
    TransitionResource(cmdList, m_IrradianceTexture.GetResource(),
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_RENDER_TARGET);
    m_CubeMapBakePass.ConvolveIrradiance(commandList, m_IrradianceTexture, m_CubeMapTexture.GetSrvIndex(),
                                         m_CubeFaceCameraCB, m_CubeMesh);
    TransitionResource(cmdList, m_IrradianceTexture.GetResource(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    // Cube map -> prefiltered environment map
    TransitionResource(cmdList, m_PrefilteredEnvMapTexture.GetResource(),
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    for (uint16_t mip{}; mip < kPrefilteredEnvMapMipCount; ++mip) {
        const float roughness = static_cast<float>(mip) / static_cast<float>(kPrefilteredEnvMapMipCount - 1);
        m_PrefilterEnvMapPass.Dispatch(commandList, m_CubeMapTexture.GetSrvIndex(),
                                       m_PrefilteredEnvMapTexture.GetUavIndex(mip), kPrefilteredEnvMapSize >> mip,
                                       roughness);
    }
    TransitionResource(cmdList, m_PrefilteredEnvMapTexture.GetResource(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    m_NeedsBake = false;
}

uint32_t SkyboxRenderer::GetIrradianceSrvIndex() const noexcept {
    return m_IrradianceTexture.GetSrvIndex();
}

uint32_t SkyboxRenderer::GetPrefilteredEnvMapSRVIndex() const noexcept {
    return m_PrefilteredEnvMapTexture.GetSrvIndex();
}

uint32_t SkyboxRenderer::GetBRDFLUTSRVIndex() const noexcept {
    return m_BRDFLUTTexture.GetSrvIndex();
}

void SkyboxRenderer::Render(CommandList& commandList, const Texture& colorTarget, const Texture& depthTarget,
                            Buffer& sceneInfoCB) {
    if (m_CubeMapTexture.GetSrvIndex() == INVALID_BINDLESS_INDEX)
        return;

    m_SkyboxPass.OnRender(commandList, m_CubeMesh, colorTarget, depthTarget, m_CubeMapTexture.GetSrvIndex(),
                          sceneInfoCB);
}

} // namespace GEngine
