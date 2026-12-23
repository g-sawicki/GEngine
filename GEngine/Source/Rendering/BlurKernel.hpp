#pragma once

#include "Interop/BlurKernel.h"

#include <cstdint>

namespace GEngine {

enum class BlurDistribution : uint8_t {
    Gaussian,
    Box,
    Triangle,
};

struct BlurKernelSettings {
    BlurDistribution Distribution{BlurDistribution::Gaussian};
    uint32_t Radius{4};
    float Sigma{2.0f};
};

class BlurKernel {
  public:
    static constexpr uint32_t MaxRadius{kMaxBlurWeights - 1};

    explicit BlurKernel(const BlurKernelSettings& settings);

    [[nodiscard]] const BlurKernelSettings& GetSettings() const noexcept { return m_Settings; }
    [[nodiscard]] uint32_t GetRadius() const noexcept { return m_Settings.Radius; }
    [[nodiscard]] const BlurWeights& GetWeights() const noexcept { return m_Weights; }

  private:
    BlurKernelSettings m_Settings;
    BlurWeights m_Weights;
};

} // namespace GEngine
