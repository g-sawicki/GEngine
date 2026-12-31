#pragma once

#include "Core/Log.hpp"
#include "Core/Utility/Defines.hpp"
#include "Platform/Windows/Window.hpp"
#include "Rendering/Renderer.hpp"
#include "Scene/AssetManager.hpp"
#include "Scene/Scene.hpp"
#include "UI/EngineWindow.hpp"

#include <concepts>
#include <cstdlib>
#include <exception>

namespace GEngine {

namespace UI {
class Overlay;
}

class Application {
  public:
    struct Specification {
        uint32_t width{};
        uint32_t height{};
        std::wstring title{};
    };

    explicit Application(const Specification& specification);
    virtual ~Application();

    GE_NO_COPY_NO_MOVE(Application)

    void Run();

  protected:
    virtual void OnUpdate(float deltaTime) = 0;
    virtual void OnBuildUI();

    [[nodiscard]] Renderer& GetRenderer() noexcept { return m_Renderer; }
    [[nodiscard]] Scene& GetScene() noexcept { return m_Scene; }
    [[nodiscard]] AssetManager& GetAssetManager() noexcept { return m_AssetManager; }

    [[nodiscard]] bool WantsUiMouseCapture() const noexcept;
    [[nodiscard]] bool WantsUiKeyboardCapture() const noexcept;

  private:
    void Render();
    void HandleResize(uint32_t width, uint32_t height);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    AssetManager m_AssetManager{};
    Scene m_Scene{};
    Window m_Window;
    Renderer m_Renderer;
    std::unique_ptr<UI::Overlay> m_UiOverlay;
    UI::EngineWindow m_EngineWindow;

    // Timing
    uint64_t m_FrameCounter{};
    double m_ElapsedSeconds{};
    std::chrono::high_resolution_clock::time_point m_PrevTime{std::chrono::high_resolution_clock::now()};
};

template <std::derived_from<Application> App>
int RunApplication(const Application::Specification& specification) {
    Log::Init();

    try {
        App app(specification);
        app.Run();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        GE_CORE_ERROR("{}", error.what());
        return EXIT_FAILURE;
    }
}

} // namespace GEngine
