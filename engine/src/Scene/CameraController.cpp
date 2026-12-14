#include <Aether/Scene/CameraController.hpp>

namespace Aether {

void CameraController::Update(Camera &camera, Window &window, float deltaTime,
                              bool viewportHovered, bool gizmoActive) {

  const bool rightMouseDown = window.IsMouseButtonDown(SDL_BUTTON_RIGHT);

  // --------------------------------------------------------
  // MOUSE LOOK ACTIVATION
  // --------------------------------------------------------

  // Only activate camera controls when the Scene View is hovered.
  if (rightMouseDown && viewportHovered && !gizmoActive && !m_MouseLookActive) {

    if (window.SetRelativeMouseMode(true)) {

      m_MouseLookActive = true;

      // Discard accumulated movement to prevent camera snapping.
      float ignoredX = 0.0f;
      float ignoredY = 0.0f;

      window.GetRelativeMouseMotion(ignoredX, ignoredY);
    }

    // --------------------------------------------------------
    // MOUSE LOOK DEACTIVATION
    // --------------------------------------------------------

    // Always release the cursor when the right mouse button is released.
    if (!rightMouseDown && m_MouseLookActive) {

      window.SetRelativeMouseMode(false);

      m_MouseLookActive = false;
    }

    // No camera movement unless mouse-look mode is active.
    if (!m_MouseLookActive) {
      return;
    }

    // --------------------------------------------------------
    // MOUSE ROTATION
    // --------------------------------------------------------

    float mouseX = 0.0f;
    float mouseY = 0.0f;

    window.GetRelativeMouseMotion(mouseX, mouseY);

    camera.ProcessMouseMovement(mouseX, mouseY);

    // --------------------------------------------------------
    // KEYBOARD MOVEMENT
    // --------------------------------------------------------

    if (window.IsKeyDown(SDL_SCANCODE_W)) {
      camera.ProcessKeyboard(CameraMovement::Forward, deltaTime);
    }

    if (window.IsKeyDown(SDL_SCANCODE_S)) {
      camera.ProcessKeyboard(CameraMovement::Backward, deltaTime);
    }

    if (window.IsKeyDown(SDL_SCANCODE_A)) {
      camera.ProcessKeyboard(CameraMovement::Left, deltaTime);
    }

    if (window.IsKeyDown(SDL_SCANCODE_D)) {
      camera.ProcessKeyboard(CameraMovement::Right, deltaTime);
    }

    if (window.IsKeyDown(SDL_SCANCODE_E)) {
      camera.ProcessKeyboard(CameraMovement::Up, deltaTime);
    }

    if (window.IsKeyDown(SDL_SCANCODE_Q)) {
      camera.ProcessKeyboard(CameraMovement::Down, deltaTime);
    }
  }
}

} // namespace Aether
