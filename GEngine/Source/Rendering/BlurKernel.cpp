#include "PCH.hpp"

#include "BlurKernel.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>

namespace GEngine {

namespace {

[[nodiscard]] float EvaluateDistribution(const BlurKernelSettings& settings, float offset) {
    switch (settings.Distribution) {
    case BlurDistribution::Box:
        return 1.0f;
    case BlurDistribution::Triangle:
        return 1.0f - offset / (static_cast<float>(settings.Radius) + 1.0f);
    case BlurDistribution::Gaussian:
    default:
        return std::exp(-(offset * offset) / (2.0f * settings.Sigma * settings.Sigma));
    }
}

[[nodiscard]] BlurWeights ComputeWeights(const BlurKernelSettings& settings) {
    std::array<float, kMaxBlurWeights> weights{};
    float total{};
    for (uint32_t i{}; i <= settings.Radius; ++i) {
        weights[i] = EvaluateDistribution(settings, static_cast<float>(i));
        total += i == 0 ? weights[i] : 2.0f * weights[i];
    }
    for (float& weight : weights)
        weight /= total;
    return std::bit_cast<BlurWeights>(weights);
}

} // namespace

BlurKernel::BlurKernel(const BlurKernelSettings& settings) : m_Settings(settings) {
    assert(settings.Sigma > 0.0f);
    m_Settings.Radius = std::min(settings.Radius, MaxRadius);
    m_Weights = ComputeWeights(m_Settings);
}

} // namespace GEngine
