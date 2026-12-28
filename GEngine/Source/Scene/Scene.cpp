#include "PCH.hpp"

#include "Scene.hpp"

#include "Core/Log.hpp"
#include "Interop/Light.h"
#include "Scene/ModelLoader.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace GEngine {

Camera& Scene::CreateCamera(const PerspectiveDesc& desc) {
    m_Camera = Camera(desc);
    return m_Camera;
}

std::vector<LightData> Scene::GetLightData() const {
    const auto totalLightCount = static_cast<uint32_t>(1 + m_PointLights.size() + m_SpotLights.size());
    if (totalLightCount > kMaxLights) {
        GE_CORE_WARN("Scene has exceeded the maximum number of lights {}/{}.", totalLightCount, kMaxLights);
    }

    std::vector<LightData> lightData;
    lightData.reserve(std::min(totalLightCount, kMaxLights));
    lightData.push_back({
        .position = {},
        .type = LightType::Directional,
        .direction = m_DirectionalLight.Direction,
        .color = m_DirectionalLight.Color,
        .intensity = m_DirectionalLight.Intensity,
    });
    for (const PointLight& pointLight : m_PointLights) {
        if (lightData.size() >= kMaxLights)
            break;
        lightData.push_back({
            .position = pointLight.Position,
            .type = LightType::Point,
            .color = pointLight.Color,
            .intensity = pointLight.Intensity,
        });
    }
    for (const SpotLight& spotLight : m_SpotLights) {
        if (lightData.size() >= kMaxLights)
            break;
        lightData.push_back({
            .position = spotLight.Position,
            .type = LightType::Spot,
            .direction = spotLight.Direction,
            .color = spotLight.Color,
            .intensity = spotLight.Intensity,
            .cosInnerCone = std::cos(DirectX::XMConvertToRadians(spotLight.InnerConeAngle)),
            .cosOuterCone = std::cos(DirectX::XMConvertToRadians(spotLight.OuterConeAngle)),
        });
    }

    return lightData;
}

} // namespace GEngine
