add_executable(Playground WIN32)

target_sources(Playground PRIVATE
    "Source/Playground.cpp"
    "Source/Playground.hpp"
    "Source/main.cpp"
)

target_link_libraries(Playground PRIVATE GEngine)
target_precompile_headers(Playground REUSE_FROM GEngine)

set(PLAYGROUND_RUNTIME_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
set_target_properties(Playground PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PLAYGROUND_RUNTIME_DIR}")

# Copy sample assets to the build output directory
add_custom_command(TARGET Playground POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets"
        "$<TARGET_FILE_DIR:Playground>/Assets"
    COMMENT "Copying Playground assets to build directory..."
)

# Copy compiled shaders next to the executable
foreach(shader IN LISTS GENGINE_SHADERS)
    get_filename_component(shader_name "${shader}" NAME)
    set(runtime_shader "${PLAYGROUND_RUNTIME_DIR}/Assets/Shaders/${shader_name}")
    add_custom_command(
        OUTPUT "${runtime_shader}"
        COMMAND ${CMAKE_COMMAND} -E copy "${shader}" "${runtime_shader}"
        DEPENDS "${shader}"
        COMMENT "Copying shader ${shader_name} to runtime directory"
        VERBATIM
    )
    list(APPEND PLAYGROUND_RUNTIME_SHADERS "${runtime_shader}")
endforeach()
add_custom_target(PlaygroundShaders DEPENDS ${PLAYGROUND_RUNTIME_SHADERS})
add_dependencies(Playground PlaygroundShaders)

# Copy Agility SDK to D3D12/
add_custom_command(TARGET Playground POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${agility_sdk_SOURCE_DIR}/build/native/bin/x64/"
        "$<TARGET_FILE_DIR:Playground>/D3D12/"
    COMMENT "Copying D3D12 Agility SDK binaries to output directory..."
)
