#include "PCH.hpp"

#include "Rendering/GpuResourceCache.hpp"

#include "Core/Utility/Image.hpp"
#include "Graphics/D3D12/Texture.hpp"
#include "Rendering/UploadEngine.hpp"

namespace GEngine {

GpuResourceCache::GpuResourceCache(Device& device, UploadEngine& uploads) : m_Device(device), m_UploadEngine(uploads) {}

void GpuResourceCache::EnsureDefaultTextures() {
    if (m_DefaultWhite)
        return;

    static constexpr uint8_t kWhitePixel[]{255, 255, 255, 255};
    static constexpr uint8_t kFlatNormalPixel[]{128, 128, 255, 255};

    const Image white = Image::FromPixels(kWhitePixel, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM);
    const Image normal = Image::FromPixels(kFlatNormalPixel, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM);

    m_DefaultWhite = CreateTexture({&white, 1});
    m_DefaultNormal = CreateTexture({&normal, 1});
}

std::shared_ptr<Texture> GpuResourceCache::CreateTexture(const std::span<const Image> mips) {
    assert(mips.size() > 0);
    const Image& image = mips.front();
    auto texture = std::make_shared<Texture>();
    const TextureDesc desc{
        .Width = image.GetWidth(),
        .Height = image.GetHeight(),
        .MipCount = static_cast<uint16_t>(mips.size()),
        .Format = image.GetFormat(),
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

    std::shared_ptr<Texture> texture = CreateTexture(mips);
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

    if (model.Materials.size() > kMaxMaterials - m_Materials.size())
        throw std::length_error("Material buffer exhausted.");

    const auto firstMaterial = static_cast<uint32_t>(m_Materials.size());
    for (const Material& material : model.Materials) {
        m_Materials.push_back({
            .BaseColorFactor = material.BaseColorFactor,
            .AlbedoIndex = srvIndexOr(material.BaseColorTextureIndex, *m_DefaultWhite),
            .NormalIndex = srvIndexOr(material.NormalTextureIndex, *m_DefaultNormal),
            .RoughnessMetallicIndex = srvIndexOr(material.RoughnessMetallic, *m_DefaultWhite),
            .MetallicFactor = material.MetallicFactor,
            .RoughnessFactor = material.RoughnessFactor,
            .AlphaCutoff = material.AlphaCutoff,
        });
    }

    for (const Mesh& mesh : model.Meshes) {
        GpuMesh gpuMesh;
        gpuMesh.Geometry = StageMesh(mesh);

        assert(mesh.MaterialIndex < model.Materials.size());
        gpuMesh.MaterialIndex = firstMaterial + mesh.MaterialIndex;
        gpuMesh.AlphaTested = model.Materials[mesh.MaterialIndex].AlphaCutoff > 0.0f;

        gpuModel.Meshes.push_back(std::move(gpuMesh));
    }

    m_Models[cpuModelId] = std::move(gpuModel);
}

const GpuModel* GpuResourceCache::FindModel(const uint32_t cpuModelId) const noexcept {
    const auto it = m_Models.find(cpuModelId);
    return it != m_Models.end() ? &it->second : nullptr;
}

} // namespace GEngine
