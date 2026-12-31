#pragma once

#include "UI/GPUProfilerPanel.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace GEngine {
struct GPUTiming;
struct RendererSettings;
} // namespace GEngine

namespace GEngine::UI {

class EngineWindow {
  public:
    void Build(RendererSettings& settings, std::span<const GPUTiming> timings);

  private:
    enum class Tab : uint8_t { Renderer, GPUProfiler };

    std::optional<Tab> m_RequestedTab;
    GPUProfilerPanel m_GPUProfilerPanel;
};

} // namespace GEngine::UI
