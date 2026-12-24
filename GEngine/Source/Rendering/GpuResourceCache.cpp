#include "PCH.hpp"

#include "Rendering/GpuResourceCache.hpp"

#include "Core/Utility/Image.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Rendering/UploadEngine.hpp"

namespace GEngine {

namespace {

[[nodiscard]] DXGI_FORMAT PickFormat(const DXGI_FORMAT format, const bool isSRGB) noexcept {
    if (isSRGB && format == DXGI_FORMAT_R8G8B8A8_UNORM)
        return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    return format;
}

} // namespace

GpuResourceCache::GpuResourceCache(Device& device, UploadEngine& uploads) : m_Device(device), m_UploadEngine(uploads) {}

void GpuResourceCache::EnsureDefaultTextures() {
    if (m_DefaultAlbedo)
        return;

    static constexpr uint8_t kWhitePixel[]{255, 255, 255, 255};
    static constexpr uint8_t kFlatNormalPixel[]{128, 128, 255, 255};
    static constexpr uint8_t kDefaultRoughnessMetallicPixel[]{255, 255, 0, 255};

    const Image albedo = Image::FromRGBA8(kWhitePixel, 1, 1);
    const Image normal = Image::FromRGBA8(kFlatNormalPixel, 1, 1);
    const Image roughnessMetallic = Image::FromRGBA8(kDefaultRoughnessMetallicPixel, 1, 1);

    m_DefaultAlbedo = CreateTexture({&albedo, 1}, false);
    m_DefaultNormal = CreateTexture({&normal, 1}, false);
    m_DefaultRoughnessMetallic = CreateTexture({&roughnessMetallic, 1}, false);
}

std::shared_ptr<Texture> GpuResourceCache::CreateTexture(const std::span<const Image> mips, const bool isSRGB) {
    assert(mips.size() > 0);
    const Image& image = mips.front();
    auto texture = std::make_shared<Texture>();
    const TextureDesc desc{
        .Width = image.GetWidth(),
        .Height = image.GetHeight(),
        .MipCount = static_cast<uint16_t>(mips.size()),
        .Format = PickFormat(image.GetFormat(), isSRGB),
        .Usage = TextureUsage::ShaderResource,
    };
    texture->Create(m_Device, desc);
    std::vector<SubresourceData> subresourceData;
    subresourceData.reserve(mips.size());
    for (const Image& mip : mips) {
        subresourceData.emplace_back(mip.GetData().data());
    }
    m_UploadEngine.UploadTexture(*texture, subresourceData);
    return texture;
}

std::shared_ptr<Texture> GpuResourceCache::GetOrCreateTexture(const TextureSource& source,
                                                              const std::span<const Image> mips) {
    std::string dedupKey;
    if (const auto* path = std::get_if<std::filesystem::path>(&source.Data)) {
        dedupKey = path->string() + (source.IsSRGB ? "#srgb" : "#linear");
        if (auto it = m_Textures.find(dedupKey); it != m_Textures.end())
            return it->second;
    }

    if (mips.empty())
        return {};

    std::shared_ptr<Texture> texture = CreateTexture(mips, source.IsSRGB);
    if (!dedupKey.empty())
        m_Textures[dedupKey] = texture;
    return texture;
}

MeshGPU GpuResourceCache::StageMesh(const Mesh& mesh) {
    MeshGPU meshGpu;
    meshGpu.VertexStride = static_cast<UINT>(sizeof(Vertex));
    meshGpu.IndexCount = static_cast<UINT>(mesh.Indices.size());
    meshGpu.BoundingBox = mesh.BoundingBox;

    if (!mesh.Vertices.empty()) {
        const UINT64 vertexBytes = mesh.Vertices.size() * sizeof(Vertex);
        const BufferDesc vbDesc{.Size = vertexBytes, .HeapType = D3D12_HEAP_TYPE_DEFAULT};
        meshGpu.VertexBuffer = Buffer{m_Device, vbDesc};
        m_UploadEngine.UploadBuffer(meshGpu.VertexBuffer, mesh.Vertices.data(), vertexBytes);
    }
    if (!mesh.Indices.empty()) {
        const UINT64 indexBytes = mesh.Indices.size() * sizeof(uint32_t);
        const BufferDesc ibDesc{.Size = indexBytes, .HeapType = D3D12_HEAP_TYPE_DEFAULT};
        meshGpu.IndexBuffer = Buffer{m_Device, ibDesc};
        m_UploadEngine.UploadBuffer(meshGpu.IndexBuffer, mesh.Indices.data(), indexBytes);
    }

    return meshGpu;
}

void GpuResourceCache::StageModel(const LoadedModel& loadedModel, const uint32_t cpuModelId) {
    const Model& model = loadedModel.Model;
    assert(loadedModel.TextureMips.size() == model.Textures.size());

    EnsureDefaultTextures();

    GpuModel gpuModel;
    gpuModel.Meshes.reserve(model.Meshes.size());

    gpuModel.Textures.reserve(model.Textures.size());
    for (size_t i{}; i < model.Textures.size(); ++i)
        gpuModel.Textures.push_back(GetOrCreateTexture(model.Textures[i], loadedModel.TextureMips[i]));

    const auto srvIndexOr = [&gpuModel](const int32_t textureIndex, const Texture& fallback) {
        if (textureIndex < 0)
            return fallback.GetSrvIndex();
        assert(static_cast<size_t>(textureIndex) < gpuModel.Textures.size());
        const std::shared_ptr<Texture>& texture = gpuModel.Textures[textureIndex];
        return texture ? texture->GetSrvIndex() : fallback.GetSrvIndex();
    };

    for (const Mesh& mesh : model.Meshes) {
        GpuMesh gpuMesh;
        gpuMesh.Geometry = StageMesh(mesh);

        assert(mesh.MaterialIndex < model.Materials.size());
        const Material& material = model.Materials[mesh.MaterialIndex];
        gpuMesh.Material.AlbedoIndex = srvIndexOr(material.BaseColorTextureIndex, *m_DefaultAlbedo);
        gpuMesh.Material.NormalIndex = srvIndexOr(material.NormalTextureIndex, *m_DefaultNormal);
        gpuMesh.Material.RoughnessMetallicIndex = srvIndexOr(material.RoughnessMetallic, *m_DefaultRoughnessMetallic);
        gpuMesh.Material.AlphaCutoff = material.AlphaCutoff;

        gpuModel.Meshes.push_back(std::move(gpuMesh));
    }

    m_Models[cpuModelId] = std::move(gpuModel);
}

const GpuModel* GpuResourceCache::FindModel(const uint32_t cpuModelId) const noexcept {
    const auto it = m_Models.find(cpuModelId);
    return it != m_Models.end() ? &it->second : nullptr;
}

} // namespace GEngine
