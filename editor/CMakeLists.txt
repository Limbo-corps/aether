# ============================================================
# Dear ImGui
# ============================================================

# Build Dear ImGui as a separate static library.
# The editor will link against this library.
add_library(AetherImGui STATIC
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp

    # SDL3 platform backend.
    third_party/imgui/backends/imgui_impl_sdl3.cpp

    # Vulkan rendering backend.
    third_party/imgui/backends/imgui_impl_vulkan.cpp
)

# Dear ImGui's core headers and backend headers.
target_include_directories(AetherImGui
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends
)

# The SDL3 and Vulkan backends need these dependencies.
target_link_libraries(AetherImGui
    PUBLIC
        SDL3::SDL3
        Vulkan::Vulkan
)

target_compile_features(AetherImGui PUBLIC cxx_std_20)

# ============================================================
# Aether Editor
# ============================================================

add_executable(AetherEditor
    src/main.cpp
    src/Core/EditorApplication.cpp

    src/UI/EditorUI.cpp
    src/UI/EditorPanelManager.cpp

    src/UI/Panels/HierarchyPanel.cpp
    src/UI/Panels/ScenePanel.cpp
    src/UI/Panels/InspectorPanel.cpp
    src/UI/Panels/ConsolePanel.cpp

    src/Renderer/EditorRenderer.cpp
)

# Allow editor source files to include headers from editor/include.
target_include_directories(AetherEditor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(AetherEditor
    PRIVATE
        AetherEngine
        AetherImGui
)

target_compile_features(AetherEditor PRIVATE cxx_std_20)
