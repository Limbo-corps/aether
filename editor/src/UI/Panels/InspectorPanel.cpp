
#include <AetherEditor/UI/Panels/InspectorPanel.hpp>

#include <Aether/Scene/Components/MeshComponent.hpp>
#include <Aether/Scene/Components/NameComponent.hpp>
#include <Aether/Scene/Components/TransformComponent.hpp>

#include <IconsFontAwesome6.h>
#include <ImGuizmo.h>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace Aether {

void InspectorPanel::OnImGuiRender(EditorContext &context) {

  // Nothing to inspect when no entity is selected.
  if (!context.selectedEntity.IsValid()) {
    ImGui::TextDisabled("Select an object to inspect its components.");
    return;
  }

  Entity &entity = context.selectedEntity;

  // ========================================================
  // ENTITY NAME
  // ========================================================

  if (entity.HasComponent<NameComponent>()) {
    auto &name = entity.GetComponent<NameComponent>();

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputText("##EntityName", &name.name);
  }

  ImGui::Separator();

  // ========================================================
  // TRANSFORM COMPONENT
  // ========================================================

  if (entity.HasComponent<TransformComponent>()) {

    auto &transform = entity.GetComponent<TransformComponent>().transform;

    if (ImGui::CollapsingHeader(ICON_FA_UP_DOWN_LEFT_RIGHT "  Transform",
                                ImGuiTreeNodeFlags_DefaultOpen)) {

      // Draw an individual reset button beside each property label.
      auto drawResetButton = [](const char *id, const char *tooltip,
                                auto resetFunction) {
        const float buttonWidth = ImGui::GetFrameHeight();

        ImGui::SameLine(ImGui::GetWindowWidth() -
                        ImGui::GetStyle().WindowPadding.x - buttonWidth);

        ImGui::PushID(id);

        if (ImGui::SmallButton(ICON_FA_ROTATE_LEFT "##Reset")) {
          resetFunction();
        }

        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip("%s", tooltip);
        }

        ImGui::PopID();
      };

      // ----------------------------------------------------
      // POSITION
      // ----------------------------------------------------

      ImGui::TextUnformatted("Position");

      drawResetButton("Position", "Reset Position",
                      [&]() { transform.position = glm::vec3(0.0f); });

      ImGui::SetNextItemWidth(-1.0f);

      ImGui::DragFloat3("##Position", &transform.position.x, 0.1f, 0.0f, 0.0f,
                        "%.3f");

      // ----------------------------------------------------
      // ROTATION
      // ----------------------------------------------------

      ImGui::TextUnformatted("Rotation");

      drawResetButton("Rotation", "Reset Rotation",
                      [&]() { transform.rotation = glm::vec3(0.0f); });

      // Engine stores radians; Inspector displays degrees.
      glm::vec3 rotationDegrees = glm::degrees(transform.rotation);

      rotationDegrees.x = glm::mod(rotationDegrees.x + 180.0f, 360.0f) - 180.0f;
      rotationDegrees.y = glm::mod(rotationDegrees.y + 180.0f, 360.0f) - 180.0f;
      rotationDegrees.z = glm::mod(rotationDegrees.z + 180.0f, 360.0f) - 180.0f;

      ImGui::SetNextItemWidth(-1.0f);

      if (ImGui::DragFloat3("##Rotation", &rotationDegrees.x, 1.0f, 0.0f, 0.0f,
                            "%.1f")) {
        transform.rotation = glm::radians(rotationDegrees);
      }

      // ----------------------------------------------------
      // SCALE
      // ----------------------------------------------------

      ImGui::TextUnformatted("Scale");

      drawResetButton("Scale", "Reset Scale",
                      [&]() { transform.scale = glm::vec3(1.0f); });

      ImGui::SetNextItemWidth(-1.0f);

      ImGui::DragFloat3("##Scale", &transform.scale.x, 0.01f, 0.0f, 0.0f,
                        "%.3f");
    }
  }

  ImGui::Separator();

  // ========================================================
  // MESH COMPONENT
  // ========================================================

  if (entity.HasComponent<MeshComponent>()) {

    const auto &meshComponent = entity.GetComponent<MeshComponent>();

    if (ImGui::CollapsingHeader(ICON_FA_CUBE "  Mesh",
                                ImGuiTreeNodeFlags_DefaultOpen)) {

      if (meshComponent.mesh) {
        ImGui::Text("Vertices: %u", meshComponent.mesh->GetVertexCount());

        ImGui::Text("Indices: %u", meshComponent.mesh->GetIndexCount());
      } else {
        ImGui::TextDisabled("No mesh assigned.");
      }
    }
  }
}

} // namespace Aether
