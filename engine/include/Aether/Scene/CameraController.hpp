
#pragma once

#include <Aether/Platform/Window.hpp>
#include <Aether/Scene/Camera.hpp>

namespace Aether {

class CameraController {
public:
  // Processes camera movement and rotation using window input.
  void Update(Camera &camera, Window &window, float deltaTime);

private:
  // Tracks whether mouse-look was active during the previous frame.
  bool m_MouseLookActive = false;
};

} // namespace Aether
