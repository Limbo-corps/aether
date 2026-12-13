#include <AetherEditor/UI/Panels/HierarchyPanel.hpp>

#include <imgui.h>

namespace Aether {

void HierarchyPanel::OnImGuiRender(EditorContext &context) {
  // The hierarchy will use the shared context to access the
  // active scene once the engine's scene and entity systems exist.
  (void)context;

  ImGui::Text("Scene Objects");
  ImGui::Separator();

  ImGui::TextDisabled("No scene loaded.");
}

} // namespace Aether
