#include "PCH.hpp"

#include "GPUProfilerPanel.hpp"

#include "Rendering/GPUProfiler.hpp"

#include <imgui.h>

namespace GEngine::UI {

void BuildGPUProfilerPanel(const std::span<const GPUTiming> timings) {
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

} // namespace GEngine::UI
