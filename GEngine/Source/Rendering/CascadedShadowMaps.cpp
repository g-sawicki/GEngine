#include "PCH.hpp"

#include "CascadedShadowMaps.hpp"

#include "Interop/Light.h"
#include "Scene/Camera.hpp"
#include "Scene/Light.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <vector>

namespace GEngine::CSM {

namespace {

struct CascadeData {
    std::vector<DirectX::XMMATRIX> ViewProjection;
    std::vector<float> FarSplits;
};

struct CascadePlane {
    std::array<DirectX::XMVECTOR, 4> Corners{};
};

std::vector<float> DivideFrustumIntoCascades(int cascadeCount, float nearZ, float farZ) {
    std::vector<float> result;
    result.reserve(cascadeCount + 1);

    constexpr float kPracticalSplitLambda = 0.85f;
    for (uint8_t i = 0; i <= cascadeCount; ++i) {
        const float fraction = static_cast<float>(i) / static_cast<float>(cascadeCount);
        const float linearDepth = nearZ + (farZ - nearZ) * fraction;
        const float logarithmicDepth = nearZ * std::pow(farZ / nearZ, fraction);
        const float depth = linearDepth * (1.0f - kPracticalSplitLambda) + logarithmicDepth * kPracticalSplitLambda;
        result.push_back(depth);
    }
    return result;
}

std::vector<CascadePlane> CalculateRectangleForEachCascadeBoundary(const Camera& camera,
                                                                   const std::vector<float>& cascadeDepths) {
    const DirectX::XMMATRIX inverseViewMatrix = DirectX::XMMatrixInverse(nullptr, camera.GetViewMatrix());
    const float fovRadians = DirectX::XMConvertToRadians(camera.GetFov());
    const float aspectRatio = camera.GetAspectRatio();

    std::vector<CascadePlane> worldSpaceCorners;
    worldSpaceCorners.reserve(cascadeDepths.size());

    for (const float depth : cascadeDepths) {
        auto halfHeight = std::tan(fovRadians / 2.0f) * depth;
        auto halfWidth = halfHeight * aspectRatio;

        DirectX::XMVECTOR bottomLeftViewSpace = DirectX::XMVectorSet(-halfWidth, -halfHeight, depth, 1.0f);
        DirectX::XMVECTOR bottomRightViewSpace = DirectX::XMVectorSet(halfWidth, -halfHeight, depth, 1.0f);
        DirectX::XMVECTOR topLeftViewSpace = DirectX::XMVectorSet(-halfWidth, halfHeight, depth, 1.0f);
        DirectX::XMVECTOR topRightViewSpace = DirectX::XMVectorSet(halfWidth, halfHeight, depth, 1.0f);

        worldSpaceCorners.emplace_back(
            CascadePlane{.Corners = {
                             DirectX::XMVector3Transform(bottomLeftViewSpace, inverseViewMatrix),
                             DirectX::XMVector3Transform(bottomRightViewSpace, inverseViewMatrix),
                             DirectX::XMVector3Transform(topLeftViewSpace, inverseViewMatrix),
                             DirectX::XMVector3Transform(topRightViewSpace, inverseViewMatrix),
                         }});
    }
    return worldSpaceCorners;
}

DirectX::XMVECTOR CalculateShadowCameraCenter(const CascadePlane& nearPlane, const CascadePlane& farPlane) {
    DirectX::XMVECTOR totalSum = DirectX::XMVectorZero();
    for (const auto& corner : nearPlane.Corners)
        totalSum = DirectX::XMVectorAdd(totalSum, corner);
    for (const auto& corner : farPlane.Corners)
        totalSum = DirectX::XMVectorAdd(totalSum, corner);

    DirectX::XMVECTOR center = DirectX::XMVectorScale(totalSum, 0.125f); // Average of 8 corners
    return center;
}

CascadeData CalculateCascadeData(const Camera& camera, const DirectionalLight& directionalLight,
                                 const ShadowSettings& settings) {
    assert(settings.CascadeCount <= kMaxCascades);
    float farZ = std::min(camera.GetFarZ(), settings.MaxFarZ);
    std::vector<float> cascadeDepths = DivideFrustumIntoCascades(settings.CascadeCount, camera.GetNearZ(), farZ);
    std::vector<CascadePlane> planes = CalculateRectangleForEachCascadeBoundary(camera, cascadeDepths);

    CascadeData result{};
    result.ViewProjection.reserve(settings.CascadeCount);
    result.FarSplits.reserve(settings.CascadeCount);

    for (uint8_t i{}; i < planes.size() - 1; ++i) {
        DirectX::XMVECTOR center = CalculateShadowCameraCenter(planes[i], planes[i + 1]);

        float radius = 0.0f;
        for (const auto& plane : {planes[i], planes[i + 1]}) {
            for (const auto& corner : plane.Corners) {
                const float dist =
                    DirectX::XMVectorGetX(DirectX::XMVector3Length(DirectX::XMVectorSubtract(corner, center)));
                radius = std::max(radius, dist);
            }
        }
        float casterMargin = 100.0f;
        float totalOffset = radius + casterMargin;

        const DirectX::XMVECTOR lightDirection =
            DirectX::XMVector3Normalize(DirectX::XMLoadFloat3(&directionalLight.Direction));
        DirectX::XMVECTOR lightPosition =
            DirectX::XMVectorSubtract(center, DirectX::XMVectorScale(lightDirection, totalOffset));

        const DirectX::XMVECTOR worldUp = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
        const DirectX::XMVECTOR worldZ = DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
        const DirectX::XMVECTOR upVector =
            std::fabs(DirectX::XMVectorGetX(DirectX::XMVector3Dot(worldUp, lightDirection))) > 0.9999f ? worldZ
                                                                                                       : worldUp;
        const DirectX::XMVECTOR lightRight =
            DirectX::XMVector3Normalize(DirectX::XMVector3Cross(upVector, lightDirection));
        const DirectX::XMVECTOR lightUp =
            DirectX::XMVector3Normalize(DirectX::XMVector3Cross(lightDirection, lightRight));

        const float texelSize = 2.0f * radius / static_cast<float>(settings.MapSize);

        DirectX::XMFLOAT4 eyeRight, eyeUp;
        DirectX::XMStoreFloat4(&eyeRight, DirectX::XMVector3Dot(lightPosition, lightRight));
        DirectX::XMStoreFloat4(&eyeUp, DirectX::XMVector3Dot(lightPosition, lightUp));

        const float snappedRight = std::floor(eyeRight.x / texelSize + 0.5f) * texelSize;
        const float snappedUp = std::floor(eyeUp.x / texelSize + 0.5f) * texelSize;

        DirectX::XMVECTOR snappedPosition = DirectX::XMVectorMultiplyAdd(
            lightRight, DirectX::XMVectorReplicate(snappedRight - eyeRight.x), lightPosition);
        snappedPosition =
            DirectX::XMVectorMultiplyAdd(lightUp, DirectX::XMVectorReplicate(snappedUp - eyeUp.x), snappedPosition);

        const DirectX::XMVECTOR snappedFocus =
            DirectX::XMVectorAdd(center, DirectX::XMVectorSubtract(snappedPosition, lightPosition));

        DirectX::XMMATRIX lightView = DirectX::XMMatrixLookAtLH(snappedPosition, snappedFocus, upVector);
        DirectX::XMMATRIX lightProj =
            DirectX::XMMatrixOrthographicOffCenterLH(-radius, radius, -radius, radius, 0.0f, totalOffset + radius);

        result.ViewProjection.push_back(DirectX::XMMatrixMultiply(lightView, lightProj));
        result.FarSplits.push_back(cascadeDepths[i + 1]);
    }

    return result;
}

} // namespace

CascadedShadowMapsData BuildCascadedShadowMapsData(const Camera& camera, const DirectionalLight& directionalLight,
                                                   const ShadowSettings& settings) {
    CascadedShadowMapsData data{
        .shadowMapTexelSize = 1.0f / static_cast<float>(settings.MapSize),
        .shadowBias = settings.Bias,
        .shadowSlopeScaleBias = settings.SlopeScaleBias,
        .normalOffsetScale = settings.NormalOffsetScale,
        .shadowEnabled = settings.Enabled ? 1u : 0u,
    };

    if (settings.Enabled) {
        const CascadeData cascadeData = CalculateCascadeData(camera, directionalLight, settings);
        data.cascadeCount = std::min<uint32_t>(static_cast<uint32_t>(cascadeData.ViewProjection.size()), kMaxCascades);
        for (uint32_t i{}; i < data.cascadeCount; ++i) {
            DirectX::XMStoreFloat4x4(&data.lightViewProjection[i], cascadeData.ViewProjection[i]);
            (&data.cascadeSplits.x)[i] = cascadeData.FarSplits[i];
        }
    }

    return data;
}

} // namespace GEngine::CSM
