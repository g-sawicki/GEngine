#pragma once

#include <cstdint>

struct CascadedShadowMapsData;

namespace GEngine {
class Camera;
struct DirectionalLight;
} // namespace GEngine

namespace GEngine::CSM {

struct ShadowSettings {
    bool Enabled{true};
    uint32_t MapSize{2048};
    float Bias{0.0005f};
    float SlopeScaleBias{4.0f};
    float NormalOffsetScale{1.0f};
    float MaxFarZ{200.0f};
    uint8_t CascadeCount{4};
};

[[nodiscard]] CascadedShadowMapsData BuildCascadedShadowMapsData(const Camera& camera,
                                                                 const DirectionalLight& directionalLight,
                                                                 const ShadowSettings& settings);

} // namespace GEngine::CSM
