#include <AetherEditor/UI/Panels/InspectorPanel.hpp>

#include <imgui.h>

namespace Aether {

void InspectorPanel::OnImGuiRender(EditorContext &context) {
  // The inspector will use the shared context to access
  // the currently selected entity once entity selection
  // is implemented in the engine.
  (void)context;

  ImGui::Text("Inspector");
  ImGui::Separator();

  ImGui::TextDisabled("Select an object to inspect its components.");
}

} // namespace Aether
