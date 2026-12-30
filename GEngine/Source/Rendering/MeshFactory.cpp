#include "PCH.hpp"

#include "MeshFactory.hpp"

#include "Scene/Model.hpp"

#include <cmath>

namespace GEngine::MeshFactory {

namespace {

void ComputeTangents(Mesh& mesh) {
    using namespace DirectX;

    struct TangentFrame {
        XMVECTOR Tangent = XMVectorZero();
        XMVECTOR Bitangent = XMVectorZero();
    };
    std::vector<TangentFrame> accumulated(mesh.Vertices.size());

    for (size_t i = 0; i + 2 < mesh.Indices.size(); i += 3) {
        const uint32_t i0 = mesh.Indices[i];
        const uint32_t i1 = mesh.Indices[i + 1];
        const uint32_t i2 = mesh.Indices[i + 2];

        const XMVECTOR p0 = XMLoadFloat3(&mesh.Vertices[i0].Position);
        const XMVECTOR edge1 = XMLoadFloat3(&mesh.Vertices[i1].Position) - p0;
        const XMVECTOR edge2 = XMLoadFloat3(&mesh.Vertices[i2].Position) - p0;

        const auto& uv0 = mesh.Vertices[i0].UV;
        const auto& uv1 = mesh.Vertices[i1].UV;
        const auto& uv2 = mesh.Vertices[i2].UV;

        const float duv1x = uv1.x - uv0.x;
        const float duv1y = uv1.y - uv0.y;
        const float duv2x = uv2.x - uv0.x;
        const float duv2y = uv2.y - uv0.y;

        const float determinant = duv1x * duv2y - duv2x * duv1y;
        if (std::abs(determinant) < 1e-7f)
            continue;

        const XMVECTOR tangent = (duv2y * edge1 - duv1y * edge2) / determinant;
        const XMVECTOR bitangent = (duv2x * edge1 - duv1x * edge2) / determinant;

        for (const uint32_t index : {i0, i1, i2}) {
            accumulated[index].Tangent += tangent;
            accumulated[index].Bitangent += bitangent;
        }
    }

    for (size_t i = 0; i < mesh.Vertices.size(); ++i) {
        Vertex& vertex = mesh.Vertices[i];
        vertex.Tangent = PackTangent(XMLoadFloat3(&vertex.Normal), accumulated[i].Tangent, accumulated[i].Bitangent);
    }
}

} // namespace

const Mesh& Cube() {
    static constexpr Vertex vertices[] = {
        // Front face (z = +0.5)
        {.Position = {-0.5f, -0.5f, 0.5f}, .Normal = {0.0f, 0.0f, 1.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {0.5f, -0.5f, 0.5f}, .Normal = {0.0f, 0.0f, 1.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {0.5f, 0.5f, 0.5f}, .Normal = {0.0f, 0.0f, 1.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {-0.5f, 0.5f, 0.5f}, .Normal = {0.0f, 0.0f, 1.0f}, .UV = {0.0f, 0.0f}},
        // Back face (z = -0.5)
        {.Position = {0.5f, -0.5f, -0.5f}, .Normal = {0.0f, 0.0f, -1.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {-0.5f, -0.5f, -0.5f}, .Normal = {0.0f, 0.0f, -1.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {-0.5f, 0.5f, -0.5f}, .Normal = {0.0f, 0.0f, -1.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {0.5f, 0.5f, -0.5f}, .Normal = {0.0f, 0.0f, -1.0f}, .UV = {0.0f, 0.0f}},
        // Left face (x = -0.5)
        {.Position = {-0.5f, -0.5f, -0.5f}, .Normal = {-1.0f, 0.0f, 0.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {-0.5f, -0.5f, 0.5f}, .Normal = {-1.0f, 0.0f, 0.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {-0.5f, 0.5f, 0.5f}, .Normal = {-1.0f, 0.0f, 0.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {-0.5f, 0.5f, -0.5f}, .Normal = {-1.0f, 0.0f, 0.0f}, .UV = {0.0f, 0.0f}},
        // Right face (x = +0.5)
        {.Position = {0.5f, -0.5f, 0.5f}, .Normal = {1.0f, 0.0f, 0.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {0.5f, -0.5f, -0.5f}, .Normal = {1.0f, 0.0f, 0.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {0.5f, 0.5f, -0.5f}, .Normal = {1.0f, 0.0f, 0.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {0.5f, 0.5f, 0.5f}, .Normal = {1.0f, 0.0f, 0.0f}, .UV = {0.0f, 0.0f}},
        // Top face (y = +0.5)
        {.Position = {-0.5f, 0.5f, 0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {0.5f, 0.5f, 0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {0.5f, 0.5f, -0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {-0.5f, 0.5f, -0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {0.0f, 0.0f}},
        // Bottom face (y = -0.5)
        {.Position = {-0.5f, -0.5f, -0.5f}, .Normal = {0.0f, -1.0f, 0.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {0.5f, -0.5f, -0.5f}, .Normal = {0.0f, -1.0f, 0.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {0.5f, -0.5f, 0.5f}, .Normal = {0.0f, -1.0f, 0.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {-0.5f, -0.5f, 0.5f}, .Normal = {0.0f, -1.0f, 0.0f}, .UV = {0.0f, 0.0f}},
    };

    static constexpr uint16_t indices[] = {
        0,  1,  2,  2,  3,  0,  // front
        4,  5,  6,  6,  7,  4,  // back
        8,  9,  10, 10, 11, 8,  // left
        12, 13, 14, 14, 15, 12, // right
        16, 17, 18, 18, 19, 16, // top
        20, 21, 22, 22, 23, 20, // bottom
    };

    static const Mesh cube = [] {
        Mesh m{.Vertices = std::vector<Vertex>(std::begin(vertices), std::end(vertices)),
               .Indices = std::vector<uint32_t>(std::begin(indices), std::end(indices))};
        ComputeTangents(m);
        m.BoundingBox = ComputeMeshBounds(m.Vertices);
        return m;
    }();
    return cube;
}

const Mesh& Plane() {
    static constexpr Vertex vertices[] = {
        {.Position = {-0.5f, 0.0f, -0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {0.0f, 1.0f}},
        {.Position = {0.5f, 0.0f, -0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {1.0f, 1.0f}},
        {.Position = {0.5f, 0.0f, 0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {1.0f, 0.0f}},
        {.Position = {-0.5f, 0.0f, 0.5f}, .Normal = {0.0f, 1.0f, 0.0f}, .UV = {0.0f, 0.0f}},
    };

    static constexpr uint16_t indices[]{0, 2, 1, 2, 0, 3};

    static const Mesh plane = [] {
        Mesh m{.Vertices = std::vector<Vertex>(std::begin(vertices), std::end(vertices)),
               .Indices = std::vector<uint32_t>(std::begin(indices), std::end(indices))};
        ComputeTangents(m);
        m.BoundingBox = ComputeMeshBounds(m.Vertices);
        return m;
    }();
    return plane;
}

} // namespace GEngine::MeshFactory
