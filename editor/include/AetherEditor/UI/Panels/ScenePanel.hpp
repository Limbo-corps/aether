#pragma once

#include <AetherEditor/UI/Panels/EditorPanel.hpp>

#include <string_view>

namespace Aether {

class ScenePanel final : public EditorPanel {
public:
  std::string_view GetID() const override { return "aether.scene"; }

  std::string_view GetTitle() const override { return "Scene View"; }

  void OnImGuiRender(EditorContext &context) override;
};

} // namespace Aether
