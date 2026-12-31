add_library(${PROJECT_NAME} STATIC)

# Shaders
include("${CMAKE_SOURCE_DIR}/cmake/ShaderCompiler.cmake")
set(SHADER_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/Assets/Shaders")
compile_shader("root_signature.hlsli" "ROOT_SIGNATURE" "rootsig_1_1" "root_signature.cso")
compile_shader("irradiance_convolution.hlsl" "IrradianceConvolutionCS" "cs_6_6" "irradiance_convolution_cs.cso")
compile_shader("default.hlsl" "VSMain" "vs_6_6" "default_vs.cso")
compile_shader("default.hlsl" "PSMain" "ps_6_6" "default_ps.cso")
compile_shader("deferred_lighting.hlsl" "DeferredLightingCS" "cs_6_6" "deferred_lighting_cs.cso")
compile_shader("gbuffer.hlsl" "VSMain" "vs_6_6" "gbuffer_vs.cso")
compile_shader("gbuffer.hlsl" "PSMain" "ps_6_6" "gbuffer_ps.cso")
compile_shader("shadow_pass.hlsl" "VSMain" "vs_6_6" "shadow_pass_vs.cso")
compile_shader("shadow_pass.hlsl" "PSMain" "ps_6_6" "shadow_pass_ps.cso")
compile_shader("bloom.hlsl" "BloomCS" "cs_6_6" "bloom_cs.cso")
compile_shader("blur.hlsl" "BlurCS" "cs_6_6" "blur_cs.cso")
compile_shader("tonemap.hlsl" "ToneMapCS" "cs_6_6" "tonemap_cs.cso")
compile_shader("fxaa.hlsl" "FxaaCS" "cs_6_6" "fxaa_cs.cso")
compile_shader("motion_vectors_resolve.hlsl" "MotionVectorsResolveCS" "cs_6_6" "motion_vectors_resolve_cs.cso")
compile_shader("brdf_lut.hlsl" "BRDFLUTCS" "cs_6_6" "brdf_lut_cs.cso")
compile_shader("prefilter_env_map.hlsl" "PrefilterEnvMapCS" "cs_6_6" "prefilter_env_map_cs.cso")
compile_shader("generate_mips.hlsl" "GenerateMipsCS" "cs_6_6" "generate_mips_cs.cso")
compile_shader("skybox.hlsl" "VSMain" "vs_6_6" "skybox_vs.cso")
compile_shader("skybox.hlsl" "PSMain" "ps_6_6" "skybox_ps.cso")
compile_shader("ssao.hlsl" "SSAOCS" "cs_6_6" "ssao_cs.cso")
compile_shader("taa_resolve.hlsl" "TAAResolveCS" "cs_6_6" "taa_resolve_cs.cso")
compile_shader("equirectangular_to_cubemap.hlsl" "EquirectangularToCubeMapCS" "cs_6_6" "equirectangular_to_cubemap_cs.cso")

set(GENGINE_SHADERS
    "${SHADER_GEN_DIR}/root_signature.cso"
    "${SHADER_GEN_DIR}/irradiance_convolution_cs.cso"
    "${SHADER_GEN_DIR}/default_vs.cso"
    "${SHADER_GEN_DIR}/default_ps.cso"
    "${SHADER_GEN_DIR}/deferred_lighting_cs.cso"
    "${SHADER_GEN_DIR}/gbuffer_vs.cso"
    "${SHADER_GEN_DIR}/gbuffer_ps.cso"
    "${SHADER_GEN_DIR}/shadow_pass_vs.cso"
    "${SHADER_GEN_DIR}/shadow_pass_ps.cso"
    "${SHADER_GEN_DIR}/bloom_cs.cso"
    "${SHADER_GEN_DIR}/blur_cs.cso"
    "${SHADER_GEN_DIR}/tonemap_cs.cso"
    "${SHADER_GEN_DIR}/fxaa_cs.cso"
    "${SHADER_GEN_DIR}/motion_vectors_resolve_cs.cso"
    "${SHADER_GEN_DIR}/brdf_lut_cs.cso"
    "${SHADER_GEN_DIR}/prefilter_env_map_cs.cso"
    "${SHADER_GEN_DIR}/generate_mips_cs.cso"
    "${SHADER_GEN_DIR}/skybox_vs.cso"
    "${SHADER_GEN_DIR}/skybox_ps.cso"
    "${SHADER_GEN_DIR}/ssao_cs.cso"
    "${SHADER_GEN_DIR}/taa_resolve_cs.cso"
    "${SHADER_GEN_DIR}/equirectangular_to_cubemap_cs.cso"
)
set(GENGINE_SHADERS "${GENGINE_SHADERS}" PARENT_SCOPE)

# Build the shaders as part of the default build; executables copy them at link time.
add_custom_target(GEngineShaders ALL DEPENDS ${GENGINE_SHADERS})
add_dependencies(GEngine GEngineShaders)

target_sources(${PROJECT_NAME} PRIVATE
    "Assets/Shaders/Interop/BRDFLUT.h"
    "Assets/Shaders/Interop/Bloom.h"
    "Assets/Shaders/Interop/Blur.h"
    "Assets/Shaders/Interop/BlurKernel.h"
    "Assets/Shaders/Interop/Common.h"
    "Assets/Shaders/Interop/Interop.h"
    "Assets/Shaders/Interop/DeferredLighting.h"
    "Assets/Shaders/Interop/EquirectangularToCubeMap.h"
    "Assets/Shaders/Interop/ForwardLighting.h"
    "Assets/Shaders/Interop/Fxaa.h"
    "Assets/Shaders/Interop/GBuffer.h"
    "Assets/Shaders/Interop/GenerateMips.h"
    "Assets/Shaders/Interop/IrradianceConvolution.h"
    "Assets/Shaders/Interop/Light.h"
    "Assets/Shaders/Interop/Material.h"
    "Assets/Shaders/Interop/PrefilterEnvMap.h"
    "Assets/Shaders/Interop/RootSignature.h"
    "Assets/Shaders/Interop/ShadowPass.h"
    "Assets/Shaders/Interop/Skybox.h"
    "Assets/Shaders/Interop/SSAO.h"
    "Assets/Shaders/Interop/TAAResolve.h"
    "Assets/Shaders/Interop/ToneMap.h"

    "Source/Core/Utility/Defines.hpp"
    "Source/Core/Utility/FreeListAllocator.cpp"
    "Source/Core/Utility/FreeListAllocator.hpp"
    "Source/Core/Utility/Image.cpp"
    "Source/Core/Utility/Image.hpp"
    "Source/Core/Utility/Math.hpp"
    "Source/Core/Utility/MersenneTwister.hpp"
    "Source/Core/Utility/MipsGenerator.cpp"
    "Source/Core/Utility/MipsGenerator.hpp"
    "Source/Core/Utility/Timer.hpp"

    "Source/Core/UI/UiOverlay.hpp"
    
    "Source/Core/Application.cpp"
    "Source/Core/Application.hpp"
    "Source/Core/CommandLine.hpp"
    "Source/Core/Input.cpp"
    "Source/Core/Input.hpp"
    "Source/Core/Log.cpp"
    "Source/Core/Log.hpp"

    "Source/Graphics/D3D12/Buffer.cpp"
    "Source/Graphics/D3D12/Buffer.hpp"
    "Source/Graphics/D3D12/CommandList.cpp"
    "Source/Graphics/D3D12/CommandList.hpp"
    "Source/Graphics/D3D12/CommandQueue.cpp"
    "Source/Graphics/D3D12/CommandQueue.hpp"
    "Source/Graphics/D3D12/D3D12Common.cpp"
    "Source/Graphics/D3D12/D3D12Common.hpp"
    "Source/Graphics/D3D12/DescriptorHeap.cpp"
    "Source/Graphics/D3D12/DescriptorHeap.hpp"
    "Source/Graphics/D3D12/Device.cpp"
    "Source/Graphics/D3D12/Device.hpp"
    "Source/Graphics/D3D12/DeviceDebug.cpp"
    "Source/Graphics/D3D12/DeviceDebug.hpp"
    "Source/Graphics/D3D12/Fence.cpp"
    "Source/Graphics/D3D12/Fence.hpp"
    "Source/Graphics/D3D12/LinearAllocator.cpp"
    "Source/Graphics/D3D12/LinearAllocator.hpp"
    "Source/Graphics/D3D12/PipelineState.cpp"
    "Source/Graphics/D3D12/PipelineState.hpp"
    "Source/Graphics/D3D12/QueryHeap.cpp"
    "Source/Graphics/D3D12/QueryHeap.hpp"
    "Source/Graphics/D3D12/RootSignature.cpp"
    "Source/Graphics/D3D12/RootSignature.hpp"
    "Source/Graphics/D3D12/Shader.cpp"
    "Source/Graphics/D3D12/Shader.hpp"
    "Source/Graphics/D3D12/SwapChain.cpp"
    "Source/Graphics/D3D12/SwapChain.hpp"
    "Source/Graphics/D3D12/Texture.cpp"
    "Source/Graphics/D3D12/Texture.hpp"

    "Source/Platform/Windows/Window.cpp"
    "Source/Platform/Windows/Window.hpp"

    "Source/Rendering/RenderPass/BRDFLUTPass.cpp"
    "Source/Rendering/RenderPass/BRDFLUTPass.hpp"
    "Source/Rendering/RenderPass/BloomPass.cpp"
    "Source/Rendering/RenderPass/BloomPass.hpp"
    "Source/Rendering/RenderPass/BlurPass.cpp"
    "Source/Rendering/RenderPass/BlurPass.hpp"
    "Source/Rendering/RenderPass/DeferredLightingPass.cpp"
    "Source/Rendering/RenderPass/DeferredLightingPass.hpp"
    "Source/Rendering/RenderPass/EquirectangularToCubeMapPass.cpp"
    "Source/Rendering/RenderPass/EquirectangularToCubeMapPass.hpp"
    "Source/Rendering/RenderPass/ForwardLightingPass.cpp"
    "Source/Rendering/RenderPass/ForwardLightingPass.hpp"
    "Source/Rendering/RenderPass/FxaaPass.cpp"
    "Source/Rendering/RenderPass/FxaaPass.hpp"
    "Source/Rendering/RenderPass/GBufferPass.cpp"
    "Source/Rendering/RenderPass/GBufferPass.hpp"
    "Source/Rendering/RenderPass/GenerateMipsPass.cpp"
    "Source/Rendering/RenderPass/GenerateMipsPass.hpp"
    "Source/Rendering/RenderPass/IrradianceConvolutionPass.cpp"
    "Source/Rendering/RenderPass/IrradianceConvolutionPass.hpp"
    "Source/Rendering/RenderPass/MotionVectorsResolvePass.cpp"
    "Source/Rendering/RenderPass/MotionVectorsResolvePass.hpp"
    "Source/Rendering/RenderPass/PassHelpers.cpp"
    "Source/Rendering/RenderPass/PassHelpers.hpp"
    "Source/Rendering/RenderPass/PrefilterEnvMapPass.cpp"
    "Source/Rendering/RenderPass/PrefilterEnvMapPass.hpp"
    "Source/Rendering/RenderPass/ShadowPass.cpp"
    "Source/Rendering/RenderPass/ShadowPass.hpp"
    "Source/Rendering/RenderPass/SkyboxPass.cpp"
    "Source/Rendering/RenderPass/SkyboxPass.hpp"
    "Source/Rendering/RenderPass/SSAOPass.cpp"
    "Source/Rendering/RenderPass/SSAOPass.hpp"
    "Source/Rendering/RenderPass/TAAResolvePass.cpp"
    "Source/Rendering/RenderPass/TAAResolvePass.hpp"
    "Source/Rendering/RenderPass/ToneMapPass.cpp"
    "Source/Rendering/RenderPass/ToneMapPass.hpp"
    
    "Source/Rendering/BlurKernel.cpp"
    "Source/Rendering/BlurKernel.hpp"
    "Source/Rendering/CascadedShadowMaps.cpp"
    "Source/Rendering/CascadedShadowMaps.hpp"
    "Source/Rendering/Components.hpp"
    "Source/Rendering/Culling.cpp"
    "Source/Rendering/Culling.hpp"
    "Source/Rendering/DrawMesh.cpp"
    "Source/Rendering/DrawMesh.hpp"
    "Source/Rendering/Frustum.hpp"
    "Source/Rendering/GPUProfiler.cpp"
    "Source/Rendering/GPUProfiler.hpp"
    "Source/Rendering/GpuResourceCache.cpp"
    "Source/Rendering/GpuResourceCache.hpp"
    "Source/Rendering/MeshFactory.cpp"
    "Source/Rendering/MeshFactory.hpp"
    "Source/Rendering/Renderer.cpp"
    "Source/Rendering/Renderer.hpp"
    "Source/Rendering/SkyboxRenderer.cpp"
    "Source/Rendering/SkyboxRenderer.hpp"
    "Source/Rendering/UploadEngine.cpp"
    "Source/Rendering/UploadEngine.hpp"

    "Source/UI/EngineWindow.cpp"
    "Source/UI/EngineWindow.hpp"
    "Source/UI/GPUProfilerPanel.cpp"
    "Source/UI/GPUProfilerPanel.hpp"
    "Source/UI/ImGui/Backends/D3D12/ImGuiD3D12RendererBackend.cpp"
    "Source/UI/ImGui/Backends/D3D12/ImGuiD3D12RendererBackend.hpp"
    "Source/UI/ImGui/Backends/Win32/ImGuiWin32PlatformBackend.cpp"
    "Source/UI/ImGui/Backends/Win32/ImGuiWin32PlatformBackend.hpp"
    "Source/UI/ImGui/ImGuiBackend.hpp"
    "Source/UI/ImGui/ImGuiLayer.cpp"
    "Source/UI/ImGui/ImGuiLayer.hpp"
    "Source/UI/RendererSettingsPanel.cpp"
    "Source/UI/RendererSettingsPanel.hpp"

    "Source/Scene/AssetManager.cpp"
    "Source/Scene/AssetManager.hpp"
    "Source/Scene/Camera.cpp"
    "Source/Scene/Camera.hpp"
    "Source/Scene/CameraController.cpp"
    "Source/Scene/CameraController.hpp"
    "Source/Scene/EntityRegistry.hpp"
    "Source/Scene/Light.hpp"
    "Source/Scene/Model.hpp"
    "Source/Scene/ModelLoader.cpp"
    "Source/Scene/ModelLoader.hpp"
    "Source/Scene/Scene.cpp"
    "Source/Scene/Scene.hpp"
    "Source/Scene/Skybox.hpp"

    "Source/PCH.hpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Shaders"
    "${agility_sdk_SOURCE_DIR}/build/native/include" # Agility SDK headers
)

target_compile_definitions(${PROJECT_NAME} PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)

if(MSVC)
	target_compile_options(${PROJECT_NAME} PUBLIC /W4 /WX /permissive- /Zc:__cplusplus /sdl /utf-8)
else()
	target_compile_options(${PROJECT_NAME} PUBLIC -Wall -Wextra -Wpedantic)
endif()

target_precompile_headers(${PROJECT_NAME} PRIVATE "Source/PCH.hpp")

target_link_libraries(${PROJECT_NAME} PUBLIC d3d12 dxgi dxguid d3dcompiler Microsoft::DirectX-Headers stb assimp spdlog imgui)
target_link_libraries(${PROJECT_NAME} PRIVATE imgui_backend_win32 imgui_backend_dx12)

if(WIN32)
    target_link_options(${PROJECT_NAME} INTERFACE /ENTRY:mainCRTStartup)
endif()

file(GLOB_RECURSE GE_FORMAT_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.hpp")

add_custom_target(format COMMAND clang-format -i ${GE_FORMAT_SOURCES} VERBATIM)
add_custom_target(format-check COMMAND clang-format --dry-run --Werror ${GE_FORMAT_SOURCES} VERBATIM)
