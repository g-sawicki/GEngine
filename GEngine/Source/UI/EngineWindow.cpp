#include "PCH.hpp"

#include "EngineWindow.hpp"

#include "RendererSettingsPanel.hpp"

#include <imgui.h>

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

void BuildEngineWindow(RendererSettings& settings) {
    static ImGuiKey requestedTab = ImGuiKey_None;
    for (const ImGuiKey shortcut : {ImGuiKey_F1}) {
        if (ImGui::IsKeyPressed(shortcut, false)) {
            requestedTab = shortcut;
            ImGui::SetNextWindowCollapsed(false);
            ImGui::SetNextWindowFocus();
        }
    }

    ImGui::SetNextWindowSize({380.0f, 360.0f}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("GEngine") && ImGui::BeginTabBar("Panels")) {
        BuildTab("Renderer (F1)", requestedTab == ImGuiKey_F1, [&] { BuildRendererSettingsPanel(settings); });
        requestedTab = ImGuiKey_None;
        ImGui::EndTabBar();
    }
    ImGui::End();
}

} // namespace GEngine::UI
