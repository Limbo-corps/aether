#include <AetherEditor/UI/Panels/ScenePanel.hpp>

#include <imgui.h>

namespace Aether {

void ScenePanel::OnImGuiRender(EditorContext &context) {
  // Get the available content area inside the Scene View panel.
  // This excludes the panel's title bar and window decorations.
  // We use these dimensions to determine how large the scene
  // should appear inside the editor.
  const ImVec2 availableSize = ImGui::GetContentRegionAvail();

  // Store the viewport dimensions in the shared editor context.
  // The renderer can use these values later to resize the
  // offscreen scene render target.
  context.sceneViewportSize = glm::vec2(availableSize.x, availableSize.y);

  // Track whether the Scene View panel is focused or hovered.
  // These flags will eventually help us route keyboard and mouse
  // input to the scene viewport (for example, camera movement).
  context.sceneViewportFocused = ImGui::IsWindowFocused();
  context.sceneViewportHovered = ImGui::IsWindowHovered();

  // Check whether the renderer has provided a valid texture.
  // The texture is an ImGui-compatible descriptor registered
  // through the Vulkan backend.
  if (context.sceneTexture != ImTextureID{}) {
    // Display the offscreen scene texture across the available
    // content area of the Scene View panel.
    //
    // ImTextureRef wraps the texture ID in the format expected
    // by this version of Dear ImGui.
    ImGui::Image(ImTextureRef{context.sceneTexture}, availableSize);
  } else {
    // Display a placeholder if the scene texture is unavailable.
    ImGui::TextDisabled("Scene render target unavailable.");
  }
}

} // namespace Aether
