#pragma once

#include <AetherEditor/UI/Panels/EditorPanel.hpp>

#include <string_view>

namespace Aether {

class ConsolePanel final : public EditorPanel {
public:
  std::string_view GetID() const override { return "aether.console"; }

  std::string_view GetTitle() const override { return "Console"; }

  void OnImGuiRender(EditorContext &context) override;
};

} // namespace Aether
