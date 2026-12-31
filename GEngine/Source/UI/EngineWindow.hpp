#pragma once

#include <span>

namespace GEngine {
struct GPUTiming;
struct RendererSettings;
} // namespace GEngine

namespace GEngine::UI {

void BuildEngineWindow(RendererSettings& settings, std::span<const GPUTiming> timings);

} // namespace GEngine::UI
