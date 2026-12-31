#include "PCH.hpp"

#include "EngineWindow.hpp"

#include "RendererSettingsPanel.hpp"
#include "Rendering/GPUProfiler.hpp"

#include <imgui.h>

#include <utility>

namespace GEngine::UI {

namespace {

template <typename BuildPanel>
void BuildTab(const char* label, const bool select, const BuildPanel& buildPanel) {
    const ImGuiTabItemFlags flags = select ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
    if (!ImGui::BeginTabItem(label, nullptr, flags))
        return;
    buildPanel();
    ImGui::EndTabItem();
}

} // namespace

void EngineWindow::Build(RendererSettings& settings, const std::span<const GPUTiming> timings) {
    m_GPUProfilerPanel.RecordFrame(timings);

    constexpr std::pair<ImGuiKey, Tab> shortcuts[]{{ImGuiKey_F1, Tab::Renderer}, {ImGuiKey_F2, Tab::GPUProfiler}};
    for (const auto [key, tab] : shortcuts) {
        if (ImGui::IsKeyPressed(key, false)) {
            m_RequestedTab = tab;
            ImGui::SetNextWindowCollapsed(false);
            ImGui::SetNextWindowFocus();
        }
    }

    ImGui::SetNextWindowSize({380.0f, 440.0f}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("GEngine") && ImGui::BeginTabBar("Panels")) {
        BuildTab("Renderer (F1)", m_RequestedTab == Tab::Renderer, [&] { BuildRendererSettingsPanel(settings); });
        BuildTab("GPU profiler (F2)", m_RequestedTab == Tab::GPUProfiler, [&] { m_GPUProfilerPanel.Build(timings); });
        m_RequestedTab.reset();
        ImGui::EndTabBar();
    }
    ImGui::End();
}

} // namespace GEngine::UI
