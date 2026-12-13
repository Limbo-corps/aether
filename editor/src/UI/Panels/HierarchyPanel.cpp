#include "Aether/Scene/Components/IDComponent.hpp"
#include "Aether/Scene/Components/NameComponent.hpp"
#include <Aether/Scene/Entity.hpp>
#include <Aether/Scene/Scene.hpp>
#include <AetherEditor/UI/Panels/HierarchyPanel.hpp>

#include <imgui.h>
#include <string>
#include <vector>

namespace Aether {

void HierarchyPanel::OnImGuiRender(EditorContext &context) {
  ImGui::Text("Scene Objects");

  // Add menu for creating scene entities.
  if (ImGui::BeginPopup("AddObjectPopup")) {
    if (ImGui::BeginMenu("3D Object")) {

      if (ImGui::MenuItem("Cube")) {
        if (context.scene != nullptr) {
          Entity entity =
              context.scene->CreatePrimitive(PrimitiveType::Cube, {}, "Cube");

          if (entity.IsValid()) {
            context.selectedEntity = entity;
          }
        }
      }

      if (ImGui::MenuItem("Cylinder")) {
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

  ImGui::SameLine();

  if (ImGui::Button("+ Add")) {
    ImGui::OpenPopup("AddObjectPopup");
  }

  ImGui::Separator();

  if (context.scene == nullptr) {
    ImGui::TextDisabled("No scene loaded.");
    return;
  }

  const std::vector<Entity> entities = context.scene->GetEntities();

  if (entities.empty()) {
    ImGui::TextDisabled("Scene is empty.");
    return;
  }

  for (const Entity &entity : entities) {
    if (!entity.IsValid()) {
      continue;
    }

    const auto &name = entity.GetComponent<NameComponent>();
    const auto &id = entity.GetComponent<IDComponent>();

    const std::string entityID = std::to_string(id.id);

    ImGui::PushID(entityID.c_str());

    const bool isSelected = context.selectedEntity == entity;

    if (ImGui::Selectable(name.name.c_str(), isSelected)) {
      context.selectedEntity = entity;
    }

    ImGui::PopID();
  }
}

} // namespace Aether
