#pragma once

#include <span>

namespace GEngine {
struct GPUTiming;
}

namespace GEngine::UI {

void BuildGPUProfilerPanel(std::span<const GPUTiming> timings);

} // namespace GEngine::UI
