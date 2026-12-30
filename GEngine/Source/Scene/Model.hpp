#pragma once

#include "Core/Utility/Image.hpp"

#include <DirectXCollision.h>

#include <cstdint>
#include <filesystem>
#include <variant>
#include <vector>

namespace GEngine {

// Vertex data
struct Vertex {
    DirectX::XMFLOAT3 Position{};
    DirectX::XMFLOAT3 Normal{};
    DirectX::XMFLOAT4 Tangent{}; // w: bitangent sign
    DirectX::XMFLOAT2 UV{};
};

[[nodiscard]] inline DirectX::XMFLOAT4 XM_CALLCONV PackTangent(DirectX::FXMVECTOR normal, DirectX::FXMVECTOR tangent,
                                                               DirectX::FXMVECTOR bitangent) noexcept {
    using namespace DirectX;
    const float handedness = XMVectorGetX(XMVector3Dot(XMVector3Cross(normal, tangent), bitangent));
    XMFLOAT4 packed;
    XMStoreFloat4(&packed, XMVectorSetW(XMVector3Normalize(tangent), handedness < 0.0f ? -1.0f : 1.0f));
    return packed;
}

// Texture
struct TextureSource {
    std::variant<std::filesystem::path, std::vector<uint8_t>> Data;
    bool IsSRGB{};
};

// Material
struct Material {
    int32_t BaseColorTextureIndex{-1};
    int32_t NormalTextureIndex{-1};
    int32_t RoughnessMetallic{-1};
    DirectX::XMFLOAT4 BaseColorFactor{1.0f, 1.0f, 1.0f, 1.0f};
    float MetallicFactor{};
    float RoughnessFactor{1.0f};
    float AlphaCutoff{};
};

[[nodiscard]] inline DirectX::BoundingBox ComputeMeshBounds(const std::vector<Vertex>& vertices) noexcept {
    DirectX::BoundingBox bounds{};
    if (!vertices.empty())
        DirectX::BoundingBox::CreateFromPoints(bounds, vertices.size(), &vertices[0].Position, sizeof(Vertex));
    return bounds;
}

// Mesh
struct Mesh {
    std::vector<Vertex> Vertices;
    std::vector<uint32_t> Indices;
    DirectX::BoundingBox BoundingBox{};
    uint32_t MaterialIndex{};
};

// Model
struct Model {
    std::vector<Mesh> Meshes;
    std::vector<Material> Materials;
    std::vector<TextureSource> Textures;
};

struct LoadedModel {
    Model Model;
    std::vector<std::vector<Image>> TextureMips;
};

} // namespace GEngine
