
#include <Aether/Scene/Components/TransformComponent.hpp>
#include <AetherEditor/UI/Panels/ScenePanel.hpp>
#include <imgui_internal.h>

#include <IconsFontAwesome6.h>
#include <ImGuizmo.h>
#include <imgui.h>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Aether {

namespace {

// Draws a compact icon-only transform tool.
//
// The active tool uses a restrained blue highlight, while
// inactive tools remain subtle. Tool names and shortcuts
// are shown on hover rather than permanently taking up space.
bool DrawToolButton(const char *icon, const char *tooltip, const char *shortcut,
                    bool active) {
  const ImVec4 activeColor(0.16f, 0.43f, 0.67f, 1.0f);
  const ImVec4 activeHovered(0.20f, 0.50f, 0.76f, 1.0f);
  const ImVec4 inactiveColor(0.0f, 0.0f, 0.0f, 0.0f);
  const ImVec4 inactiveHovered(0.25f, 0.28f, 0.32f, 1.0f);

  ImGui::PushStyleColor(ImGuiCol_Button, active ? activeColor : inactiveColor);
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                        active ? activeHovered : inactiveHovered);
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeHovered);

  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));

  const bool pressed = ImGui::Button(icon, ImVec2(32.0f, 30.0f));

  if (ImGui::IsItemHovered()) {
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(tooltip);
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", shortcut);
    ImGui::EndTooltip();
  }

  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(3);

  return pressed;
}

} // namespace

void ScenePanel::OnImGuiRender(EditorContext &context) {

  // --------------------------------------------------------
  // TOOL STATE
  // --------------------------------------------------------

  static int operation = 0; // 0: Translate, 1: Rotate, 2: Scale
  static bool localMode = false;

  const bool rightMouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Right);

  // Free-roam camera navigation has exclusive control of input.
  const bool cameraNavigationActive = context.cameraFreeRoamActive;

  // Keyboard shortcuts are active only while the Scene View
  // has focus and the gizmo is not being manipulated.
  if (context.sceneViewportFocused && !ImGuizmo::IsUsing() && !rightMouseDown &&
      !cameraNavigationActive) {
    if (ImGui::IsKeyPressed(ImGuiKey_W))
      operation = 0;

    if (ImGui::IsKeyPressed(ImGuiKey_E))
      operation = 1;

    if (ImGui::IsKeyPressed(ImGuiKey_R))
      operation = 2;
  }

  // --------------------------------------------------------
  // SCENE VIEW TOOLBAR
  // --------------------------------------------------------

  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(5.0f, 3.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(3.0f, 2.0f));

  // Transform tools.
  if (DrawToolButton(ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT, "Move", "W",
                     operation == 0)) {
    operation = 0;
  }

  ImGui::SameLine(0.0f, 3.0f);

  if (DrawToolButton(ICON_FA_ROTATE, "Rotate", "E", operation == 1)) {
    operation = 1;
  }

  ImGui::SameLine(0.0f, 3.0f);

  if (DrawToolButton(ICON_FA_UP_RIGHT_AND_DOWN_LEFT_FROM_CENTER, "Scale", "R",
                     operation == 2)) {
    operation = 2;
  }

  // Subtle separator between transform tools and coordinate mode.
  ImGui::SameLine(0.0f, 9.0f);

  ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.35f, 0.37f, 0.40f, 0.65f));

  ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

  ImGui::PopStyleColor();

  ImGui::SameLine(0.0f, 9.0f);

  // Coordinate space selector.
  ImGui::SetNextItemWidth(92.0f);

  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

  const char *modeLabel = localMode ? "Local" : "World";

  if (ImGui::BeginCombo("##CoordinateSpace", modeLabel,
                        ImGuiComboFlags_HeightSmall)) {
    if (ImGui::Selectable("World", !localMode)) {
      localMode = false;
    }

    if (ImGui::Selectable("Local", localMode)) {
      localMode = true;
    }

    ImGui::EndCombo();
  }

  ImGui::PopStyleVar();

  ImGui::PopStyleVar(2);

  // Thin separator below the toolbar.
  ImGui::Spacing();
  ImGui::Separator();

  // --------------------------------------------------------
  // VIEWPORT
  // --------------------------------------------------------

  const ImVec2 availableSize = ImGui::GetContentRegionAvail();

  context.sceneViewportSize = glm::vec2(availableSize.x, availableSize.y);

  context.sceneViewportFocused = ImGui::IsWindowFocused();

  if (availableSize.x <= 0.0f || availableSize.y <= 0.0f) {
    return;
  }

  if (context.sceneTexture == ImTextureID{}) {
    ImGui::TextDisabled("Scene render target unavailable.");
    return;
  }

  const ImVec2 imageMin = ImGui::GetCursorScreenPos();

  ImGui::Image(ImTextureRef{context.sceneTexture}, availableSize);
  // Camera navigation is only available while hovering
  // the actual rendered Scene View viewport.
  context.sceneViewportHovered = ImGui::IsItemHovered();

  // --------------------------------------------------------
  // GIZMO VALIDATION
  // --------------------------------------------------------

  if (!context.selectedEntity.IsValid() ||
      !context.selectedEntity.HasComponent<TransformComponent>()) {
    return;
  }

  // Do not allow gizmo manipulation while RMB is being used
  // for free-roam camera navigation.
  if (rightMouseDown) {
    return;
  }

  auto &transform =
      context.selectedEntity.GetComponent<TransformComponent>().transform;

  // --------------------------------------------------------
  // IMGUIZMO SETUP
  // --------------------------------------------------------

  ImGuizmo::SetDrawlist();

  ImGuizmo::SetRect(imageMin.x, imageMin.y, availableSize.x, availableSize.y);

  glm::mat4 view = context.editorCamera.GetViewMatrix();
  glm::mat4 projection = context.editorCamera.GetProjectionMatrix();

  // ImGuizmo expects the conventional projection orientation.
  // Undo Vulkan's vertical projection flip.
  projection[1][1] *= -1.0f;

  glm::mat4 model = transform.GetModelMatrix();

  const ImGuizmo::OPERATION gizmoOperation = operation == 0
                                                 ? ImGuizmo::TRANSLATE
                                             : operation == 1 ? ImGuizmo::ROTATE
                                                              : ImGuizmo::SCALE;

  const ImGuizmo::MODE gizmoMode =
      localMode ? ImGuizmo::LOCAL : ImGuizmo::WORLD;

  // --------------------------------------------------------
  // GIZMO MANIPULATION
  // --------------------------------------------------------

  const bool manipulated =
      ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection),
                           gizmoOperation, gizmoMode, glm::value_ptr(model));

  if (!manipulated) {
    return;
  }

  // --------------------------------------------------------
  // APPLY TRANSFORM
  // --------------------------------------------------------

  switch (operation) {

  case 0: {
    // Translation.
    transform.position = glm::vec3(model[3]);
    break;
  }

  case 1: {
    // Rotation.
    // Remove scale from the basis vectors before converting
    // the rotation matrix into a quaternion.
    glm::mat3 rotationMatrix(model);

    for (int i = 0; i < 3; ++i) {
      const float axisLength = glm::length(rotationMatrix[i]);

      if (axisLength > 0.000001f) {
        rotationMatrix[i] /= axisLength;
      }
    }

    const glm::quat rotationQuaternion =
        glm::normalize(glm::quat_cast(rotationMatrix));

    transform.SetRotationQuaternion(rotationQuaternion);
    break;
  }

  case 2: {
    // Scaling.
    float translation[3];
    float rotationDegrees[3];
    float scale[3];

    ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(model), translation,
                                          rotationDegrees, scale);

    transform.scale = glm::vec3(scale[0], scale[1], scale[2]);
    break;
  }

  default:
    break;
  }
}

} // namespace Aether
