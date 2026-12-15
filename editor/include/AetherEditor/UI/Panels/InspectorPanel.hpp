#pragma once

#include <AetherEditor/UI/Panels/EditorPanel.hpp>

#include <string_view>

namespace Aether {

class InspectorPanel final : public EditorPanel {
public:
  std::string_view GetID() const override { return "aether.inspector"; }

  std::string_view GetTitle() const override { return "Inspector"; }

  void OnImGuiRender(EditorContext &context) override;
};

} // namespace Aether
