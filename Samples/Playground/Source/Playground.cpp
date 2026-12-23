#include "Playground.hpp"

#include "Core/Input.hpp"
#include "Core/Log.hpp"
#include "Core/Utility/Image.hpp"
#include "Core/Utility/MersenneTwister.hpp"
#include "Core/Utility/Timer.hpp"
#include "Rendering/BlurKernel.hpp"
#include "Rendering/Components.hpp"
#include "Rendering/MeshFactory.hpp"
#include "Scene/Light.hpp"
#include "Scene/Model.hpp"

#include <imgui.h>

#include <cmath>

using namespace DirectX;

namespace {

void BuildBlurKernelUI(GEngine::BlurKernel& kernel) {
    constexpr const char* distributions[]{"Gaussian", "Box", "Triangle"};
    GEngine::BlurKernelSettings settings = kernel.GetSettings();

    int distribution = static_cast<int>(settings.Distribution);
    bool changed = ImGui::Combo("Distribution", &distribution, distributions, IM_ARRAYSIZE(distributions));
    settings.Distribution = static_cast<GEngine::BlurDistribution>(distribution);

    int radius = static_cast<int>(settings.Radius);
    changed |= ImGui::SliderInt("Radius", &radius, 0, static_cast<int>(GEngine::BlurKernel::MaxRadius), "%d",
                                ImGuiSliderFlags_AlwaysClamp);
    settings.Radius = static_cast<uint32_t>(radius);

    ImGui::BeginDisabled(settings.Distribution != GEngine::BlurDistribution::Gaussian);
    changed |= ImGui::SliderFloat("Sigma", &settings.Sigma, 0.1f, 32.0f, "%.2f",
                                  ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic);
    ImGui::EndDisabled();

    if (changed)
        kernel = GEngine::BlurKernel(settings);
}

} // namespace

Playground::Playground(Specification specification) : Application(specification) {
    GEngine::Camera& camera = m_Scene.CreateCamera({
        .FovDegrees = 70.0f,
        .AspectRatio = static_cast<float>(specification.width) / static_cast<float>(specification.height),
        .NearZ = 0.1f,
        .FarZ = 1000.0f,
    });
    camera.SetPosition({20.0f, 6.0f, 20.0f});
    m_CameraController = GEngine::CameraController(&camera);
}

void Playground::OnInit() {
    GE_SCOPED_TIMER("Playground initialized successfully");

    XMFLOAT3 lightDirection;
    XMStoreFloat3(&lightDirection, XMVector3Normalize(XMVectorSet(1.0f, -4.0f, 2.0f, 0.0f)));
    m_Scene.SetDirectionalLight({
        .Direction = lightDirection,
        .Intensity = 16.0f,
        .Color = {1.0f, 1.0f, 1.0f},
    });

    m_Scene.AddPointLight({
        .Position = {10.0f, 7.0f, 20.0f},
        .Intensity = 50.0f,
        .Color = {1.0f, 0.6f, 0.3f},
    });

    m_Scene.AddSpotLight({
        .Position = {30.0f, 7.0f, 20.0f},
        .Intensity = 10.0f,
        .Direction = {0.0f, -1.0f, 0.0f},
        .Color = {3.0f, 0.6f, 1.0f},
        .InnerConeAngle = 45.0f,
        .OuterConeAngle = 60.0f,
    });

    const std::filesystem::path containerTexturePath{"Assets\\Textures\\Container\\container2.png"};
    const GEngine::Material containerMaterial{.BaseColorTextureIndex = 0};
    const GEngine::TextureSource containerTexture{.Data = containerTexturePath, .IsSRGB = true};

    GEngine::AssetManager& assetManager = m_AssetManager;

    const GEngine::ModelHandle cubeModel = assetManager.AddModel(GEngine::Model{
        .Meshes = {GEngine::MeshFactory::Cube()},
        .Materials = {containerMaterial},
        .Textures = {containerTexture},
    });
    const GEngine::ModelHandle planeModel = assetManager.AddModel(GEngine::Model{
        .Meshes = {GEngine::MeshFactory::Plane()},
        .Materials = {containerMaterial},
        .Textures = {containerTexture},
    });

    const GEngine::ModelHandle porscheModel =
        m_AssetManager.LoadModel("Assets\\Models\\1975_porsche_911_930_turbo\\scene.gltf");
    const GEngine::ModelHandle sponzaModel = m_AssetManager.LoadModel("Assets\\Models\\Sponza\\glTF\\Sponza.gltf");

    auto& ecs = m_Scene.GetEntityRegistry();

    // Cubes at random positions
    using RNG = GEngine::MersenneTwister;
    RNG::Seed(42);
    for (uint32_t i{}; i < 10; ++i) {
        GEngine::Entity cube = ecs.Create();
        ecs.AddComponent<GEngine::Transform>(cube, GEngine::Transform{.Position = {
                                                                          RNG::GetRandom(-10.0f, 10.0f),
                                                                          RNG::GetRandom(0.5f, 10.0f),
                                                                          RNG::GetRandom(-10.0f, 10.0f),
                                                                      }});
        ecs.AddComponent<GEngine::ModelComponent>(cube, GEngine::ModelComponent{.Model = cubeModel});
    }

    // Ground plane
    GEngine::Entity plane = ecs.Create();
    ecs.AddComponent<GEngine::Transform>(plane, GEngine::Transform{.Scale = {500.0f, 1.0f, 500.0f}});
    ecs.AddComponent<GEngine::ModelComponent>(plane,
                                              GEngine::ModelComponent{.Model = planeModel, .ShadowCaster = false});

    // Porsche
    GEngine::Entity porsche = ecs.Create();
    ecs.AddComponent<GEngine::Transform>(porsche, GEngine::Transform{});
    ecs.AddComponent<GEngine::ModelComponent>(porsche, GEngine::ModelComponent{.Model = porscheModel});

    // Sponza
    GEngine::Entity sponza = ecs.Create();
    ecs.AddComponent<GEngine::Transform>(sponza, GEngine::Transform{.Position = {20.0f, 5.0f, 20.0f}});
    ecs.AddComponent<GEngine::ModelComponent>(sponza, GEngine::ModelComponent{.Model = sponzaModel});

    m_Scene.SetSkybox(GEngine::Skybox{.Path = "Assets\\Textures\\Skybox\\citrus_orchard_road_puresky_4k.hdr"});
}

void Playground::OnUpdate(float deltaTime) {
    UpdateCamera(deltaTime);
}

void Playground::OnBuildUI() {
    constexpr const char* toneMapModes[]{"Reinhard", "Extended Reinhard", "Uncharted 2", "ACES"};
    auto& settings = m_Renderer->GetSettings();
    if (ImGui::Begin("Rendering")) {
        if (ImGui::CollapsingHeader("Bloom")) {
            ImGui::SliderFloat("Threshold", &settings.Bloom.Threshold, 0.0f, 5.0f);
            ImGui::SliderFloat("Intensity", &settings.Bloom.Intensity, 0.0f, 3.0f);
            ImGui::PushID("Bloom");
            BuildBlurKernelUI(settings.Bloom.Blur);
            ImGui::PopID();
        }

        if (ImGui::CollapsingHeader("SSAO blur")) {
            ImGui::PushID("SSAO blur");
            BuildBlurKernelUI(settings.SSAO.Blur);
            ImGui::PopID();
        }

        if (ImGui::CollapsingHeader("Tone mapping")) {
            int toneMapMode = static_cast<int>(settings.ToneMapping.Mode);
            if (ImGui::Combo("Operator", &toneMapMode, toneMapModes, IM_ARRAYSIZE(toneMapModes)))
                settings.ToneMapping.Mode = static_cast<ToneMapMode>(toneMapMode);
            if (settings.ToneMapping.Mode == ToneMapMode::ExtendedReinhard)
                ImGui::SliderFloat("Max white", &settings.ToneMapping.MaxWhite, 1.0f, 16.0f);
        }
    }
    ImGui::End();
}

void Playground::UpdateCamera(float deltaTime) {
    // Build camera input from keyboard and mouse.
    GEngine::CameraInput input{};
    if (!WantsUiKeyboardCapture()) {
        input.MoveForward = GEngine::Input::IsKeyDown('W');
        input.MoveBack = GEngine::Input::IsKeyDown('S');
        input.MoveRight = GEngine::Input::IsKeyDown('D');
        input.MoveLeft = GEngine::Input::IsKeyDown('A');
        input.MoveUp = GEngine::Input::IsKeyDown(VK_SPACE);
        input.MoveDown = GEngine::Input::IsKeyDown(VK_SHIFT);
    }

    // Mouse delta: right-click toggles mouse look.
    {
        bool rightDown{GEngine::Input::IsKeyDown(VK_RBUTTON)};

        if (WantsUiMouseCapture()) {
            if (m_MouseCaptured) {
                m_MouseCaptured = false;
                GEngine::Input::ShowCursor(true);
            }
        } else if (rightDown && !m_MouseCaptured) {
            m_MouseCaptured = true;
            m_PrevCursorPos = GEngine::Input::GetCursorPosition();
            GEngine::Input::HideCursor();
        } else if (!rightDown && m_MouseCaptured) {
            m_MouseCaptured = false;
            GEngine::Input::ShowCursor(true);
        }

        if (m_MouseCaptured) {
            POINT cursorPos{GEngine::Input::GetCursorPosition()};
            input.MouseDeltaX = static_cast<float>(cursorPos.x - m_PrevCursorPos.x);
            input.MouseDeltaY = static_cast<float>(cursorPos.y - m_PrevCursorPos.y);
            GEngine::Input::SetCursorPosition(m_PrevCursorPos.x, m_PrevCursorPos.y);
        }
    }

    m_CameraController.Update(deltaTime, input);
}
