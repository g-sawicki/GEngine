#pragma once

#include "Core/UI/UiOverlay.hpp"
#include "Core/Utility/Defines.hpp"
#include "Platform/Windows/Window.hpp"
#include "Rendering/Renderer.hpp"
#include "Scene/Scene.hpp"

namespace GEngine {

class Application {
  public:
    struct Specification {
        uint32_t width{};
        uint32_t height{};
        std::wstring title{};
    };

    Application(const Specification& specification);
    virtual ~Application() = default;

    GE_NO_COPY_NO_MOVE(Application)

    int Run();

  protected:
    virtual void OnInit();
    virtual void OnUpdate(float deltaTime) = 0;
    virtual void OnBuildUI();

    [[nodiscard]] bool WantsUiMouseCapture() const noexcept;
    [[nodiscard]] bool WantsUiKeyboardCapture() const noexcept;

  private:
    void OnDestroy();
    void Render();
    void BuildRendererUI();
    void HandleResize(uint32_t width, uint32_t height);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

  protected:
    AssetManager m_AssetManager{};
    std::unique_ptr<Renderer> m_Renderer{};
    Scene m_Scene{};

  private:
    std::unique_ptr<Window> m_Window;
    std::unique_ptr<UI::Overlay> m_UiOverlay;

    Specification m_Specification{};
    DeviceDesc m_DeviceDesc{};

    // Timing
    uint64_t m_FrameCounter{};
    double m_ElapsedSeconds{};
    std::chrono::high_resolution_clock::time_point m_PrevTime{std::chrono::high_resolution_clock::now()};
};

} // namespace GEngine
