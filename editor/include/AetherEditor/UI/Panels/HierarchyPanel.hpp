#pragma once

#include <AetherEditor/UI/Panels/EditorPanel.hpp>

#include <string_view>

namespace Aether {

class HierarchyPanel final : public EditorPanel {
public:
  std::string_view GetID() const override { return "aether.hierarchy"; }

  std::string_view GetTitle() const override { return "Hierarchy"; }

  void OnImGuiRender(EditorContext &context) override;
};

} // namespace Aether
