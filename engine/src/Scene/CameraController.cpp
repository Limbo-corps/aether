#include <Aether/Scene/CameraController.hpp>

namespace Aether {

void CameraController::Update(Camera &camera, Window &window, float deltaTime,
                              bool viewportHovered, bool gizmoActive) {

  const bool rightMouseDown = window.IsMouseButtonDown(SDL_BUTTON_RIGHT);
  const bool middleMouseDown = window.IsMouseButtonDown(SDL_BUTTON_MIDDLE);

  // Comsume wheel input every frame so unused scroll events
  // do not accumulate while the Scene View is not hovered.
  const float scrollDelta = window.ConsumeMouseWheelDelta();

  // Zoom only when the pointer is over the Scene View and
  // camera navigation is not blocked by a gizmo.
  if (viewportHovered && !gizmoActive && scrollDelta != 0.0f) {
    camera.ProcessZoom(scrollDelta * camera.movementSpeed * 0.2f);
  }

  // --------------------------------------------------------
  // NAVIGATION STATE
  // --------------------------------------------------------

  // Navigation can START only while hovering the Scene View.
  //
  // Once navigation starts, it remains active until the
  // corresponding mouse button is released. This is important
  // because relative mouse mode can invalidate ImGui hover state.

  const bool wantsLook = rightMouseDown &&
                         (viewportHovered || m_MouseLookActive) &&
                         (!gizmoActive || m_MouseLookActive);

  const bool wantsPan = !rightMouseDown && middleMouseDown &&
                        (viewportHovered || m_MousePanActive) &&
                        (!gizmoActive || m_MousePanActive);

  const bool wantsMouseCapture = wantsLook || wantsPan;
  const bool mouseCaptured = m_MouseLookActive || m_MousePanActive;

  // --------------------------------------------------------
  // MOUSE CAPTURE
  // --------------------------------------------------------

  if (wantsMouseCapture && !mouseCaptured) {

    if (window.SetRelativeMouseMode(true)) {

      // Discard accumulated movement from before capture.
      float ignoredX = 0.0f;
      float ignoredY = 0.0f;

      window.GetRelativeMouseMotion(ignoredX, ignoredY);

      m_MouseLookActive = wantsLook;
      m_MousePanActive = wantsPan;

    } else {
      m_MouseLookActive = false;
      m_MousePanActive = false;
      return;
    }

  } else if (!wantsMouseCapture && mouseCaptured) {

    window.SetRelativeMouseMode(false);

    m_MouseLookActive = false;
    m_MousePanActive = false;
    return;
  }

  if (!m_MouseLookActive && !m_MousePanActive) {
    return;
  }

  // --------------------------------------------------------
  // RELATIVE MOUSE MOVEMENT
  // --------------------------------------------------------

  float mouseX = 0.0f;
  float mouseY = 0.0f;

  window.GetRelativeMouseMotion(mouseX, mouseY);

  if (m_MouseLookActive) {
    camera.ProcessMouseMovement(mouseX, mouseY);
  } else if (m_MousePanActive) {
    camera.ProcessPan(mouseX, mouseY);
  }

  // --------------------------------------------------------
  // KEYBOARD MOVEMENT (RMB LOOK MODE ONLY)
  // --------------------------------------------------------

  if (!m_MouseLookActive) {
    return;
  }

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

} // namespace Aether
