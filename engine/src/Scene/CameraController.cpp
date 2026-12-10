
#include <Aether/Scene/CameraController.hpp>

namespace Aether {

void CameraController::Update(Camera &camera, Window &window, float deltaTime) {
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

  // --------------------------------------------------------
  // MOUSE LOOK
  // --------------------------------------------------------

  if (window.IsMouseButtonDown(SDL_BUTTON_RIGHT)) {

    // Activate relative mouse mode only when RMB is first pressed.
    if (!m_MouseLookActive) {
      window.SetRelativeMouseMode(true);

      // Discard the initial mouse movement to prevent camera snapping.
      float ignoredX = 0.0f;
      float ignoredY = 0.0f;

      window.GetRelativeMouseMotion(ignoredX, ignoredY);

      m_MouseLookActive = true;
    } else {
      float mouseX = 0.0f;
      float mouseY = 0.0f;

      window.GetRelativeMouseMotion(mouseX, mouseY);

      camera.ProcessMouseMovement(mouseX, mouseY);
    }

  } else {
    // Restore the cursor when RMB is released.
    if (m_MouseLookActive) {
      window.SetRelativeMouseMode(false);
      m_MouseLookActive = false;
    }
  }
}

} // namespace Aether
