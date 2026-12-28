#include "PCH.hpp"

#include "RendererSettingsWindow.hpp"

#include "Rendering/Renderer.hpp"

#include <imgui.h>

#include <string>

namespace GEngine::UI {

namespace {

void BuildBlurKernel(BlurKernel& kernel) {
    constexpr const char* distributions[]{"Gaussian", "Box", "Triangle"};
    BlurKernelSettings settings = kernel.GetSettings();

    int distribution = static_cast<int>(settings.Distribution);
    bool changed = ImGui::Combo("Blur distribution", &distribution, distributions, IM_ARRAYSIZE(distributions));
    settings.Distribution = static_cast<BlurDistribution>(distribution);

    int radius = static_cast<int>(settings.Radius);
    changed |= ImGui::SliderInt("Blur radius", &radius, 0, static_cast<int>(BlurKernel::MaxRadius), "%d",
                                ImGuiSliderFlags_AlwaysClamp);
    settings.Radius = static_cast<uint32_t>(radius);

    ImGui::BeginDisabled(settings.Distribution != BlurDistribution::Gaussian);
    changed |= ImGui::SliderFloat("Blur sigma", &settings.Sigma, 0.1f, 32.0f, "%.2f",
                                  ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic);
    ImGui::EndDisabled();

    if (changed)
        kernel = BlurKernel(settings);
}

void BuildShadows(CSM::ShadowSettings& settings) {
    if (ImGui::BeginCombo("Map size", std::to_string(settings.MapSize).c_str())) {
        for (const uint32_t size : {512u, 1024u, 2048u, 4096u}) {
            if (ImGui::Selectable(std::to_string(size).c_str(), size == settings.MapSize))
                settings.MapSize = size;
        }
        ImGui::EndCombo();
    }
}

void BuildSSAO(RenderPass::SSAOSettings& settings) {
    ImGui::SliderFloat("Sample radius", &settings.SampleRadius, 0.01f, 1.0f, "%.3f");
    BuildBlurKernel(settings.Blur);
}

void BuildAntiAliasing(AntiAliasingSettings& settings) {
    if (ImGui::RadioButton("None", settings.Mode == AntiAliasingMode::None))
        settings.Mode = AntiAliasingMode::None;
    ImGui::SameLine();
    if (ImGui::RadioButton("FXAA", settings.Mode == AntiAliasingMode::Fxaa))
        settings.Mode = AntiAliasingMode::Fxaa;
    ImGui::SameLine();
    if (ImGui::RadioButton("TAA", settings.Mode == AntiAliasingMode::Taa))
        settings.Mode = AntiAliasingMode::Taa;

    if (settings.Mode == AntiAliasingMode::Fxaa) {
        ImGui::SliderFloat("Subpixel", &settings.Fxaa.Subpix, 0.0f, 1.0f);
        ImGui::SliderFloat("Edge threshold", &settings.Fxaa.EdgeThreshold, 0.063f, 0.333f);
        ImGui::SliderFloat("Edge threshold min", &settings.Fxaa.EdgeThresholdMin, 0.0312f, 0.0833f);
    } else if (settings.Mode == AntiAliasingMode::Taa) {
        ImGui::TextUnformatted("Jitter samples");
        ImGui::SameLine();
        if (ImGui::RadioButton("8", settings.Taa.JitterSampleCount == 8))
            settings.Taa.JitterSampleCount = 8;
        ImGui::SameLine();
        if (ImGui::RadioButton("16", settings.Taa.JitterSampleCount == 16))
            settings.Taa.JitterSampleCount = 16;
        ImGui::SliderFloat("Blend factor", &settings.Taa.BlendFactor, 0.02f, 0.5f);
    }
}

void BuildBloom(RenderPass::BloomSettings& settings) {
    ImGui::SliderFloat("Threshold", &settings.Threshold, 0.0f, 5.0f);
    ImGui::SliderFloat("Intensity", &settings.Intensity, 0.0f, 3.0f);
    BuildBlurKernel(settings.Blur);
}

void BuildToneMapping(RenderPass::ToneMapSettings& settings) {
    constexpr const char* modes[]{"Reinhard", "Extended Reinhard", "Uncharted 2", "ACES"};
    int mode = static_cast<int>(settings.Mode);
    if (ImGui::Combo("Operator", &mode, modes, IM_ARRAYSIZE(modes)))
        settings.Mode = static_cast<ToneMapMode>(mode);
    if (settings.Mode == ToneMapMode::ExtendedReinhard)
        ImGui::SliderFloat("Max white", &settings.MaxWhite, 1.0f, 16.0f);
}

template <typename Settings>
void BuildSection(const char* name, Settings& settings, void (*build)(Settings&)) {
    if (!ImGui::CollapsingHeader(name))
        return;
    ImGui::PushID(name);
    build(settings);
    ImGui::PopID();
}

} // namespace

void BuildRendererSettingsWindow(RendererSettings& settings) {
    if (ImGui::Begin("Renderer")) {
        if (ImGui::RadioButton("Forward", settings.Mode == RenderMode::Forward))
            settings.Mode = RenderMode::Forward;
        ImGui::SameLine();
        if (ImGui::RadioButton("Deferred", settings.Mode == RenderMode::Deferred))
            settings.Mode = RenderMode::Deferred;

        BuildSection("Shadows", settings.Shadows, BuildShadows);

        ImGui::BeginDisabled(settings.Mode != RenderMode::Deferred);
        BuildSection("SSAO", settings.SSAO, BuildSSAO);
        ImGui::EndDisabled();

        BuildSection("Anti-aliasing", settings.AntiAliasing, BuildAntiAliasing);
        BuildSection("Bloom", settings.Bloom, BuildBloom);
        BuildSection("Tone mapping", settings.ToneMapping, BuildToneMapping);
    }
    ImGui::End();
}

} // namespace GEngine::UI
