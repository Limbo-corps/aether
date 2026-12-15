#pragma once

#include <Aether/Platform/Window.hpp>
#include <Aether/Scene/Camera.hpp>

namespace Aether {

class CameraController {
public:
  // Processes camera input only when the Scene View is active.
  void Update(Camera &camera, Window &window, float deltaTime,
              bool viewportHovered = true, bool gizmoActive = false);

  // Allows the editor UI to know when camera navigation has captured the mouse.
  bool IsMouseLookActive() const {
    return m_MouseLookActive || m_MousePanActive;
  }

private:
  // Tracks whether right mouse button camera-look mode is active.
  bool m_MouseLookActive = false;
  bool m_MousePanActive = false;
};

} // namespace Aether
