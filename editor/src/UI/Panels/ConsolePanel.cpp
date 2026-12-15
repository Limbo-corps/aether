#include <AetherEditor/UI/Panels/ConsolePanel.hpp>

#include <imgui.h>

namespace Aether {

void ConsolePanel::OnImGuiRender(EditorContext &context) {
  // The console will eventually receive log messages from
  // the engine and editor through a shared logging system.
  (void)context;

  ImGui::Text("Aether Editor Console");
  ImGui::Separator();

  ImGui::Text("[Info] Aether Editor initialized successfully.");
  ImGui::TextDisabled("No additional log messages.");
}

} // namespace Aether
