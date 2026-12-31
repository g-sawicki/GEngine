#include "PCH.hpp"

#include "GPUProfilerPanel.hpp"

#include "Rendering/GPUProfiler.hpp"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <format>
#include <string>

namespace GEngine::UI {

void GPUProfilerPanel::RecordFrame(const std::span<const GPUTiming> timings) {
    if (timings.empty())
        return;

    m_SamplePeak = std::max(m_SamplePeak, static_cast<float>(timings.front().Milliseconds));
    m_SampleSeconds += ImGui::GetIO().DeltaTime;
    if (m_SampleSeconds < kSecondsPerSample)
        return;

    for (; m_SampleSeconds >= kSecondsPerSample; m_SampleSeconds -= kSecondsPerSample) {
        m_FrameHistory[m_OldestSample] = m_SamplePeak;
        m_OldestSample = (m_OldestSample + 1) % kHistorySampleCount;
    }
    m_SamplePeak = 0.0f;
}

void GPUProfilerPanel::Build(const std::span<const GPUTiming> timings) const {
    const float framesPerSecond = ImGui::GetIO().Framerate;
    ImGui::Text("%.0f FPS (%.2f ms)", framesPerSecond, 1000.0f / framesPerSecond);
    BuildGraph();

    if (!ImGui::BeginTable("Timings", 2, ImGuiTableFlags_RowBg))
        return;

    ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("ms", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableHeadersRow();

    for (const GPUTiming& timing : timings) {
        ImGui::TableNextColumn();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                             static_cast<float>(timing.Depth) * ImGui::GetStyle().IndentSpacing);
        ImGui::TextUnformatted(timing.Name.data(), timing.Name.data() + timing.Name.size());
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", timing.Milliseconds);
    }
    ImGui::EndTable();
}

void GPUProfilerPanel::BuildGraph() const {
    const float peak = std::ranges::max(m_FrameHistory);
    const std::string overlay = std::format("GPU frame, {:.0f} s peak: {:.2f} ms", kHistorySeconds, peak);
    ImGui::PlotLines("##GPU frame history", m_FrameHistory.data(), static_cast<int>(kHistorySampleCount),
                     static_cast<int>(m_OldestSample), overlay.c_str(), 0.0f, peak * 1.5f, {-FLT_MIN, 80.0f});
}

} // namespace GEngine::UI
