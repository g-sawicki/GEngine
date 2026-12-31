#pragma once

#include <array>
#include <cstddef>
#include <span>

namespace GEngine {
struct GPUTiming;
}

namespace GEngine::UI {

class GPUProfilerPanel {
  public:
    void RecordFrame(std::span<const GPUTiming> timings);
    void Build(std::span<const GPUTiming> timings) const;

  private:
    static constexpr float kHistorySeconds = 5.0f;
    static constexpr size_t kHistorySampleCount = 300;
    static constexpr float kSecondsPerSample = kHistorySeconds / kHistorySampleCount;

    void BuildGraph() const;

    std::array<float, kHistorySampleCount> m_FrameHistory{};
    size_t m_OldestSample{};
    float m_SampleSeconds{};
    float m_SamplePeak{};
};

} // namespace GEngine::UI
