#define GLM_ENABLE_EXPERIMENTAL
#include <Aether/Scene/Components/TransformComponent.hpp>
#include <AetherEditor/UI/Panels/ScenePanel.hpp>
#include <imgui_internal.h>

#include <imgui.h>

#include <ImGuizmo.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/euler_angles.hpp>

namespace Aether {

void ScenePanel::OnImGuiRender(EditorContext &context) {
  static int operation = 0; // 0: Translate, 1: Rotate, 2: Scale
  static bool localMode = false;

  // Keyboard shortcuts are active only while the Scene View is focused.
  if (context.sceneViewportFocused && !ImGuizmo::IsUsing()) {
    if (ImGui::IsKeyPressed(ImGuiKey_W))
      operation = 0;

    if (ImGui::IsKeyPressed(ImGuiKey_E))
      operation = 1;

    if (ImGui::IsKeyPressed(ImGuiKey_R))
      operation = 2;
  }

  // Gizmo toolbar
  ImGui::Text("Transform:");
  ImGui::SameLine();

  if (ImGui::RadioButton("Translate (W)", operation == 0))
    operation = 0;

  ImGui::SameLine();
  if (ImGui::RadioButton("Rotate (E)", operation == 1))
    operation = 1;

  ImGui::SameLine();
  if (ImGui::RadioButton("Scale (R)", operation == 2))
    operation = 2;

  ImGui::SameLine();
  ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
  ImGui::SameLine();

  ImGui::Checkbox("Local", &localMode);

  const ImVec2 availableSize = ImGui::GetContentRegionAvail();

  context.sceneViewportSize = glm::vec2(availableSize.x, availableSize.y);
  context.sceneViewportFocused = ImGui::IsWindowFocused();
  context.sceneViewportHovered = ImGui::IsWindowHovered();

  if (context.sceneTexture == ImTextureID{}) {
    ImGui::TextDisabled("Scene render target unavailable.");
    return;
  }

  const ImVec2 imageMin = ImGui::GetCursorScreenPos();

  ImGui::Image(ImTextureRef{context.sceneTexture}, availableSize);

  // Draw gizmo over the Scene View image.
  if (!context.selectedEntity.IsValid() ||
      !context.selectedEntity.HasComponent<TransformComponent>() ||
      availableSize.x <= 0.0f || availableSize.y <= 0.0f) {
    return;
  }

  ImGuizmo::SetDrawlist();
  ImGuizmo::SetRect(imageMin.x, imageMin.y, availableSize.x, availableSize.y);

  auto &transform =
      context.selectedEntity.GetComponent<TransformComponent>().transform;

  glm::mat4 view = context.editorCamera.GetViewMatrix();
  glm::mat4 projection = context.editorCamera.GetProjectionMatrix();

  // ImGuizmo expects the conventional Y orientation.
  // Undo the Vulkan projection's vertical flip for gizmo calculations.
  projection[1][1] *= -1.0f;

  glm::mat4 model = transform.GetModelMatrix();

  ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;

  switch (operation) {
  case 1:
    gizmoOperation = ImGuizmo::ROTATE;
    break;
  case 2:
    gizmoOperation = ImGuizmo::SCALE;
    break;
  default:
    gizmoOperation = ImGuizmo::TRANSLATE;
    break;
  }

  const ImGuizmo::MODE gizmoMode =
      localMode ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

  if (ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection),
                           gizmoOperation, gizmoMode, glm::value_ptr(model))) {

    if (operation == 0) {
      // Translation: update position only.
      transform.position = glm::vec3(model[3]);
    } else if (operation == 1) {
      // Extract rotation without allowing scale to affect the result.
      glm::mat4 rotationMatrix = model;

      for (int i = 0; i < 3; ++i) {
        glm::vec3 axis = glm::vec3(rotationMatrix[i]);
        const float axisLength = glm::length(axis);

        if (axisLength > 0.000001f) {
          axis /= axisLength;
          rotationMatrix[i] = glm::vec4(axis, 0.0f);
        }
      }

      // Extract Euler angles using Aether's XYZ rotation convention.
      float x, y, z;
      glm::extractEulerAngleXYZ(rotationMatrix, x, y, z);

      transform.rotation = glm::vec3(x, y, z);
    } else if (operation == 2) {
      // Scaling: update scale only.
      float translation[3];
      float rotationDegrees[3];
      float scale[3];

      ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(model), translation,
                                            rotationDegrees, scale);

      transform.scale = glm::vec3(scale[0], scale[1], scale[2]);
    }
  }
}

} // namespace Aether
