#pragma once

#include <AetherEditor/UI/EditorContext.hpp>

#include <string_view>

namespace Aether {

// Base interface for all editor windows.
//
// The panel manager owns panel instances and controls their
// ImGui window lifecycle. Concrete panels only implement their
// own contents and provide identifying information.
class EditorPanel {
public:
  virtual ~EditorPanel() = default;

  // Stable identifier used by the panel registry.
  // Unlike the display title, this should never change.
  virtual std::string_view GetID() const = 0;

  // Human-readable name displayed in the editor interface.
  virtual std::string_view GetTitle() const = 0;

  // Submit the panel's contents for the current ImGui frame.
  // The panel manager handles ImGui::Begin() and ImGui::End().
  virtual void OnImGuiRender(EditorContext &context) = 0;
};

} // namespace Aether
