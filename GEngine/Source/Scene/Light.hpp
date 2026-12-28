#pragma once

#include <DirectXMath.h>

namespace GEngine {

struct DirectionalLight {
    DirectX::XMFLOAT3 Direction{0.0f, -1.0f, 0.0f};
    float Intensity{1.0f};
    DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
};

struct PointLight {
    DirectX::XMFLOAT3 Position{};
    float Intensity{1.0f};
    DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
};

struct SpotLight {
    DirectX::XMFLOAT3 Position{};
    float Intensity{1.0f};
    DirectX::XMFLOAT3 Direction{0.0f, -1.0f, 0.0f};
    DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
    float InnerConeAngle{45.0f};
    float OuterConeAngle{60.0f};
};

} // namespace GEngine
