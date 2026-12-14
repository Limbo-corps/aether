#include <AetherEditor/UI/Panels/ScenePanel.hpp>

#include <imgui.h>

namespace Aether {

void ScenePanel::OnImGuiRender(EditorContext &context) {

  const ImVec2 availableSize = ImGui::GetContentRegionAvail();

  context.sceneViewportSize = glm::vec2(availableSize.x, availableSize.y);

  context.sceneViewportFocused = ImGui::IsWindowFocused();
  context.sceneViewportHovered = ImGui::IsWindowHovered();

  if (context.sceneTexture != ImTextureID{}) {
    ImGui::Image(ImTextureRef{context.sceneTexture}, availableSize);
  } else {
    ImGui::TextDisabled("Scene render target unavailable.");
  }
}

} // namespace Aether
