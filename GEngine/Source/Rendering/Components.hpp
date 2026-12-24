#pragma once

#include "Graphics/D3D12/Buffer.hpp"

#include <DirectXCollision.h>
#include <DirectXMath.h>
#include <d3d12.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace GEngine {

class Texture;

struct Transform {
    DirectX::XMFLOAT3 Position{0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT4 Rotation{0.0f, 0.0f, 0.0f, 1.0f};
    DirectX::XMFLOAT3 Scale{1.0f, 1.0f, 1.0f};

    [[nodiscard]] DirectX::XMMATRIX GetMatrix() const noexcept {
        return DirectX::XMMatrixAffineTransformation(DirectX::XMLoadFloat3(&Scale), DirectX::XMVectorZero(),
                                                     DirectX::XMLoadFloat4(&Rotation),
                                                     DirectX::XMLoadFloat3(&Position));
    }
};

struct MeshGPU {
    Buffer VertexBuffer{};
    Buffer IndexBuffer{};
    UINT VertexStride{};
    UINT IndexCount{};

    DirectX::BoundingBox BoundingBox{};
    D3D_PRIMITIVE_TOPOLOGY PrimitiveTopology{D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST};
};

struct MaterialGPU {
    uint32_t AlbedoIndex{};
    uint32_t NormalIndex{};
    uint32_t RoughnessMetallicIndex{};
    float AlphaCutoff{};
};

struct RenderInstance {
    const MeshGPU* Mesh{};
    MaterialGPU Material{};
    DirectX::XMFLOAT3X4 World{};
    DirectX::XMFLOAT3X4 Normal{};
    DirectX::XMFLOAT3X4 PreviousWorld{};
    DirectX::BoundingBox BoundingBox{};
    bool ShadowCaster{true};
};

struct MeshBatch {
    const MeshGPU* Mesh{};
    MaterialGPU Material{};
    uint32_t InstanceStart{};
    uint32_t InstanceCount{};
};

struct GpuMesh {
    MeshGPU Geometry{};
    MaterialGPU Material{};
};

struct GpuModel {
    std::vector<GpuMesh> Meshes;
    std::vector<std::shared_ptr<Texture>> Textures;
};

struct ModelHandle {
    uint32_t Id{};

    bool IsValid() const { return Id != 0; }
    bool operator==(const ModelHandle& other) const { return Id == other.Id; }
};

struct ModelComponent {
    ModelHandle Model{};
    bool ShadowCaster{true};
};

} // namespace GEngine
