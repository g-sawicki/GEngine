#include "PCH.hpp"

#include "Application.hpp"
#include "CommandLine.hpp"
#include "Interop/SSAO.h"
#include "Log.hpp"
#include "UI/ImGui/Backends/Win32/ImGuiWin32PlatformBackend.hpp"
#include "UI/ImGui/ImGuiLayer.hpp"

#include <imgui.h>

namespace GEngine {

Application::Application(const Specification& specification) : m_Specification(specification) {}

int Application::Run() {
    Log::Init();
    const HINSTANCE hInstance{::GetModuleHandle(nullptr)};

    std::vector<CommandLine::Argument> args{
        {&m_DeviceDesc.UseWARP, L"--warp"},
    };
    AppendDeviceDebugArguments(m_DeviceDesc.Debug, args);
    CommandLine::Parse(args);

    // Create the window.
    m_Window =
        std::make_unique<Window>(hInstance, m_Specification.title, m_Specification.width, m_Specification.height);

    // Set up callbacks.
    m_Window->SetMessageCallback(
        [this](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) { return HandleMessage(hwnd, msg, wp, lp); });
    m_Window->SetResizeCallback([this](uint32_t width, uint32_t height) { HandleResize(width, height); });

    m_Renderer =
        std::make_unique<Renderer>(m_Window->GetHandle(), m_Window->GetClientWidth(), m_Window->GetClientHeight(),
                                   m_DeviceDesc, m_Scene.GetShadowConfig().MapSize);
    auto platformBackend = std::make_unique<UI::ImGuiWin32PlatformBackend>(m_Window->GetHandle());
    auto rendererBackend = m_Renderer->CreateUiRendererBackend();
    m_UiOverlay = std::make_unique<UI::ImGuiLayer>(std::move(platformBackend), std::move(rendererBackend));

    OnInit();

    GE_CORE_INFO("Running the application.");
    int result{m_Window->Run([this]() {
        // Delta time
        auto now{std::chrono::high_resolution_clock::now()};
        float deltaTime{std::min(std::chrono::duration<float>(now - m_PrevTime).count(), 0.25f)};
        m_PrevTime = now;

        // FPS counter
        ++m_FrameCounter;
        m_ElapsedSeconds += deltaTime;
        if (m_ElapsedSeconds > 1.0) {
            auto fps{static_cast<double>(m_FrameCounter) / m_ElapsedSeconds};
            OutputDebugStringA(std::format("FPS: {:.1f}\n", fps).c_str());

            m_FrameCounter = 0;
            m_ElapsedSeconds = 0.0;
        }

        m_UiOverlay->BeginFrame();
        OnUpdate(deltaTime);
        OnBuildUI();
        BuildRendererUI();
        Render();

        // Check for device removal after present
        if (m_Renderer->IsDeviceRemoved()) {
            m_Window->Quit();
        }
    })};

    OnDestroy();

    m_Renderer.reset();

    return result;
}

void Application::OnInit() {}

void Application::OnBuildUI() {}

void Application::BuildRendererUI() {
    RendererSettings& settings = m_Renderer->GetSettings();
    ImGui::Begin("Renderer");
    if (ImGui::RadioButton("Forward", settings.Mode == RenderMode::Forward))
        settings.Mode = RenderMode::Forward;
    ImGui::SameLine();
    if (ImGui::RadioButton("Deferred", settings.Mode == RenderMode::Deferred))
        settings.Mode = RenderMode::Deferred;

    ImGui::SeparatorText("SSAO");
    ImGui::BeginDisabled(settings.Mode != RenderMode::Deferred);
    ImGui::SliderFloat("Radius", &settings.SSAO.SampleRadius, 0.01f, 1.0f, "%.3f");
    ImGui::EndDisabled();

    ImGui::SeparatorText("Anti-aliasing");
    AntiAliasingSettings& antiAliasing = settings.AntiAliasing;
    if (ImGui::RadioButton("None", antiAliasing.Mode == AntiAliasingMode::None))
        antiAliasing.Mode = AntiAliasingMode::None;
    ImGui::SameLine();
    if (ImGui::RadioButton("FXAA", antiAliasing.Mode == AntiAliasingMode::Fxaa))
        antiAliasing.Mode = AntiAliasingMode::Fxaa;
    ImGui::SameLine();
    if (ImGui::RadioButton("TAA", antiAliasing.Mode == AntiAliasingMode::Taa))
        antiAliasing.Mode = AntiAliasingMode::Taa;

    if (antiAliasing.Mode == AntiAliasingMode::Fxaa) {
        ImGui::SliderFloat("Subpixel", &antiAliasing.Fxaa.Subpix, 0.0f, 1.0f);
        ImGui::SliderFloat("Edge threshold", &antiAliasing.Fxaa.EdgeThreshold, 0.063f, 0.333f);
        ImGui::SliderFloat("Edge threshold min", &antiAliasing.Fxaa.EdgeThresholdMin, 0.0312f, 0.0833f);
    } else if (antiAliasing.Mode == AntiAliasingMode::Taa) {
        ImGui::TextUnformatted("Jitter samples");
        ImGui::SameLine();
        if (ImGui::RadioButton("8", antiAliasing.Taa.JitterSampleCount == 8))
            antiAliasing.Taa.JitterSampleCount = 8;
        ImGui::SameLine();
        if (ImGui::RadioButton("16", antiAliasing.Taa.JitterSampleCount == 16))
            antiAliasing.Taa.JitterSampleCount = 16;
        ImGui::SliderFloat("Blend factor", &antiAliasing.Taa.BlendFactor, 0.02f, 0.5f);
    }

    ImGui::End();
}

bool Application::WantsUiMouseCapture() const noexcept {
    return m_UiOverlay && m_UiOverlay->WantsMouseCapture();
}

bool Application::WantsUiKeyboardCapture() const noexcept {
    return m_UiOverlay && m_UiOverlay->WantsKeyboardCapture();
}

void Application::OnDestroy() {
    if (m_UiOverlay) {
        m_Renderer->Flush();
        m_UiOverlay->Shutdown();
        m_UiOverlay.reset();
    }
    if (m_Renderer)
        m_Renderer->Destroy();
}

void Application::HandleResize(uint32_t width, uint32_t height) {
    m_Renderer->OnResize(width, height);

    const float aspectRatio = static_cast<float>(std::max(1u, width)) / static_cast<float>(std::max(1u, height));
    m_Scene.GetActiveCamera().SetAspectRatio(aspectRatio);
}

void Application::Render() {
    m_Renderer->Render(m_Scene, m_AssetManager, m_UiOverlay.get());
}

LRESULT Application::HandleMessage([[maybe_unused]] HWND hwnd, UINT message, WPARAM wParam,
                                   [[maybe_unused]] LPARAM lParam) {
    if (m_UiOverlay) {
        const UI::WindowMessage windowMessage{hwnd, message, static_cast<uintptr_t>(wParam),
                                              static_cast<intptr_t>(lParam)};
        if (m_UiOverlay->HandleMessage(windowMessage))
            return 0;
    }

    switch (message) {
    case WM_SYSKEYDOWN:
    case WM_KEYDOWN: {
        const bool alt{(::GetAsyncKeyState(VK_MENU) & 0x8000) != 0};
        if (wParam == VK_F11 || (wParam == VK_RETURN && alt)) {
            m_Window->ToggleFullscreen();
            return 0;
        }

        if (WantsUiKeyboardCapture())
            break;

        switch (wParam) {
        case 'V':
            m_Renderer->SetVSync(!m_Renderer->IsVSyncEnabled());
            return 0;
        case VK_ESCAPE:
            m_Window->Quit();
            return 0;
        case VK_RBUTTON:
            return 0;
        }
    } break;
    case WM_SYSCHAR:
        return 0;
    }

    // Signal that the message was not handled — Window will forward to DefWindowProc.
    return -1;
}

} // namespace GEngine
