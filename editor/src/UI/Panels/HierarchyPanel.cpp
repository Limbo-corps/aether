
#include <Aether/Scene/Components/IDComponent.hpp>
#include <Aether/Scene/Components/NameComponent.hpp>
#include <Aether/Scene/Entity.hpp>
#include <Aether/Scene/Scene.hpp>

#include <AetherEditor/UI/Panels/HierarchyPanel.hpp>

#include <IconsFontAwesome6.h>
#include <imgui.h>

#include <string>
#include <vector>

namespace Aether {

void HierarchyPanel::OnImGuiRender(EditorContext &context) {

  ImGui::TextUnformatted(ICON_FA_LAYER_GROUP "  Scene Objects");

  // ========================================================
  // ADD OBJECT MENU
  // ========================================================

  ImGui::SameLine();

  if (ImGui::Button(ICON_FA_PLUS " Add")) {
    ImGui::OpenPopup("AddObjectPopup");
  }

  if (ImGui::BeginPopup("AddObjectPopup")) {

    if (ImGui::BeginMenu("3D Object")) {

      if (ImGui::MenuItem(ICON_FA_CUBE "  Cube")) {
        if (context.scene != nullptr) {
          Entity entity =
              context.scene->CreatePrimitive(PrimitiveType::Cube, {}, "Cube");

          if (entity.IsValid()) {
            context.selectedEntity = entity;
          }
        }
      }

      if (ImGui::MenuItem(ICON_FA_CUBE "  Cylinder")) {
        if (context.scene != nullptr) {
          Entity entity = context.scene->CreatePrimitive(
              PrimitiveType::Cylinder, {}, "Cylinder");

          if (entity.IsValid()) {
            context.selectedEntity = entity;
          }
        }
      }

      ImGui::EndMenu();
    }

    ImGui::EndPopup();
  }

  ImGui::Separator();

  // ========================================================
  // SCENE VALIDATION
  // ========================================================

  if (context.scene == nullptr) {
    ImGui::TextDisabled("No scene loaded.");
    return;
  }

  const std::vector<Entity> entities = context.scene->GetEntities();

  if (entities.empty()) {
    ImGui::TextDisabled("Scene is empty.");
    return;
  }

  // ========================================================
  // ENTITY LIST
  // ========================================================

  for (const Entity &entity : entities) {

    if (!entity.IsValid() || !entity.HasComponent<NameComponent>() ||
        !entity.HasComponent<IDComponent>()) {
      continue;
    }

    const auto &name = entity.GetComponent<NameComponent>();
    const auto &id = entity.GetComponent<IDComponent>();

    ImGui::PushID(static_cast<int>(id.id));

    const bool isSelected = context.selectedEntity == entity;

    // Display a cube icon beside every GameObject.
    const std::string label = std::string(ICON_FA_CUBE "  ") + name.name;

    if (ImGui::Selectable(label.c_str(), isSelected)) {
      context.selectedEntity = entity;
    }

    ImGui::PopID();
  }
}

} // namespace Aether
