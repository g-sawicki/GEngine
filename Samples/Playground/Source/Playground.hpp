#pragma once

#include "Core/Application.hpp"
#include "Scene/CameraController.hpp"

class Playground final : public GEngine::Application {
  public:
    explicit Playground(const Specification& specification);

    void OnUpdate(float deltaTime) override;

  private:
    void UpdateCamera(float deltaTime);

    GEngine::CameraController m_CameraController{};

    // Mouse tracking
    POINT m_PrevCursorPos{};
    bool m_MouseCaptured{};
};
