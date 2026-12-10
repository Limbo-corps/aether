
#include <Aether/Core/Input.hpp>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_mouse.h>

#include <iostream>

namespace Aether {

bool Input::IsKeyDown(SDL_Scancode key) {
  // Retrieve SDL's current keyboard state.
  const bool *keyboardState = SDL_GetKeyboardState(nullptr);

  return keyboardState[key];
}

bool Input::IsMouseButtonDown(Uint8 button) {
  // Retrieve the bitmask of currently held mouse buttons.
  const SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);

  return (buttons & SDL_BUTTON_MASK(button)) != 0;
}

void Input::GetRelativeMouseMotion(float &x, float &y) {
  // Retrieve accumulated mouse movement since the previous call.
  SDL_GetRelativeMouseState(&x, &y);
}

void Input::SetRelativeMouseMode(SDL_Window *window, bool enabled) {
  if (!window) {
    return;
  }

  // Enable or disable relative mouse capture.
  if (!SDL_SetWindowRelativeMouseMode(window, enabled)) {
    std::cerr << "[Aether] Failed to change relative mouse mode: "
              << SDL_GetError() << '\n';
  }
}

} // namespace Aether
