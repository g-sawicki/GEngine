include(FetchContent)

# DirectX-Headers
FetchContent_Declare(
    DirectX-Headers
    GIT_REPOSITORY https://github.com/microsoft/DirectX-Headers.git
    GIT_TAG        v1.614.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(DirectX-Headers)

# stb
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        21866938dc8288aec83f31bb02e655a0d3847cd7
)
FetchContent_Declare(
    stb_image_resize
    GIT_REPOSITORY https://github.com/nothings/stb_image_resize.git
    GIT_TAG        7ac3d1fd2d38e4b5969b3c1a472c8e6eb0dfea2b
)
FetchContent_MakeAvailable(stb stb_image_resize)
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE "${stb_SOURCE_DIR}" "${stb_image_resize_SOURCE_DIR}")

# assimp
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG        v6.0.5
    GIT_SHALLOW    TRUE
)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(assimp)

# Agility SDK
FetchContent_Declare(
    agility_sdk
    URL "https://www.nuget.org/api/v2/package/Microsoft.Direct3D.D3D12/1.619.5"
    DOWNLOAD_NO_EXTRACT FALSE
)
FetchContent_MakeAvailable(agility_sdk)
set(agility_sdk_SOURCE_DIR "${agility_sdk_SOURCE_DIR}" CACHE INTERNAL "Agility SDK Source Directory")

# spdlog
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.17.0
    GIT_SHALLOW    TRUE
)
set(SPDLOG_USE_STD_FORMAT ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(spdlog)

# Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.92.9b-docking
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
)
target_include_directories(imgui PUBLIC "${imgui_SOURCE_DIR}")

if(WIN32)
    add_library(imgui_backend_win32 STATIC "${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp")
    target_link_libraries(imgui_backend_win32 PUBLIC imgui)

    add_library(imgui_backend_dx12 STATIC "${imgui_SOURCE_DIR}/backends/imgui_impl_dx12.cpp")
    target_link_libraries(imgui_backend_dx12 PUBLIC imgui d3d12 dxgi)
endif()
