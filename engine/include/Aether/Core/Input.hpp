
#pragma once

#include <SDL3/SDL.h>

namespace Aether {

class Input {
public:
  // Checks whether a keyboard key is currently held.
  static bool IsKeyDown(SDL_Scancode key);

  // Checks whether a mouse button is currently held.
  static bool IsMouseButtonDown(Uint8 button);

  // Retrieves relative mouse movement since the previous call.
  static void GetRelativeMouseMotion(float &x, float &y);

  // Enables or disables relative mouse mode for the active window.
  static void SetRelativeMouseMode(SDL_Window *window, bool enabled);
};

} // namespace Aether
