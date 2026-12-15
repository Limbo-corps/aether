#pragma once

#include <Aether/Scene/Camera.hpp>
#include <Aether/Scene/Entity.hpp>
#include <glm/vec2.hpp>
#include <imgui.h>

namespace Aether {

class Scene;

// Holds state shared between editor panels.
//
// Panels receive the same context instance, allowing them to
// communicate through shared editor state without directly
// depending on or referencing one another.
struct EditorContext {
  // Camera used to navigate the scene displayed in the editor.
  Camera editorCamera = [] {
    Camera camera;
    camera.position = {0.0f, 5.0f, 8.0f};
    camera.yaw = -90.0f;
    camera.pitch = -32.0f;
    return camera;
  }();

  Scene *scene = nullptr;
  // Entity currently selected in the Hierarchy or Scene View.
  Entity selectedEntity;

  // Available scene viewport dimensions, measured in pixels.
  // Scene rendering will use these dimensions when creating
  // or resizing its offscreen rendering target.
  glm::vec2 sceneViewportSize{0.0f};

  // ImGui texture identifier for the offscreen Scene View image.
  ImTextureID sceneTexture{};

  // These flags distinguish input intended for the scene viewport
  // from input intended for other editor panels.
  bool sceneViewportFocused = false;
  bool sceneViewportHovered = false;

  // True while the editor camera has captured the mouse for navigation.
  bool cameraFreeRoamActive = false;
};

} // namespace Aether
