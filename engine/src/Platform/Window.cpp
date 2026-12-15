
#include <Aether/Platform/Window.hpp>

// SDL headers for error reporting, event handling,
// initialization, and window management.
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_oldnames.h>
#include <SDL3/SDL_video.h>
#include <iostream>

namespace Aether {

// ============================================================
// CONSTRUCTOR
// ============================================================

Window::Window(const std::string &title, int width, int height) {

  // --------------------------------------------------------
  // 1. INITIALIZE SDL
  // --------------------------------------------------------

  // SDL must be initialized before we can create windows
  // or use SDL's video subsystem.
  //
  // SDL_Init() returns true on success and false on failure.
  if (!SDL_Init(SDL_INIT_VIDEO)) {

    std::cerr << "[Aether] SDL initialization failed: " << SDL_GetError()
              << '\n';

    return;
  }

  // --------------------------------------------------------
  // 2. CREATE THE WINDOW
  // --------------------------------------------------------

  // Create an SDL window using the requested title and dimensions.
  //
  // SDL_WINDOW_VULKAN tells SDL that this window will be used
  // as a rendering surface for Vulkan.
  //
  // We do not create an OpenGL context because Aether uses Vulkan.
  m_Window = SDL_CreateWindow(title.c_str(), width, height,
                              SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);

  // Check whether SDL successfully created the window.
  if (!m_Window) {

    std::cerr << "[Aether] Window creation failed: " << SDL_GetError() << '\n';

    // SDL initialized successfully, but window creation failed.
    // Shut down SDL before returning.
    SDL_Quit();

    return;
  }

  std::cout << "[Aether] Window created successfully.\n";
}

// ============================================================
// DESTRUCTOR
// ============================================================

Window::~Window() {

  // --------------------------------------------------------
  // 1. DESTROY THE WINDOW
  // --------------------------------------------------------

  // Destroy the SDL window if it was successfully created.
  //
  // SDL_DestroyWindow() releases the resources associated
  // with the window.
  if (m_Window) {
    SDL_DestroyWindow(m_Window);
    m_Window = nullptr;
  }

  // --------------------------------------------------------
  // 2. SHUT DOWN SDL
  // --------------------------------------------------------

  // Release SDL resources initialized by SDL_Init().
  SDL_Quit();

  std::cout << "[Aether] Window destroyed.\n";
}

// ============================================================
// WINDOW ACCESSORS
// ============================================================

SDL_Window *Window::GetNativeWindow() const {

  // Return the underlying SDL window pointer.
  //
  // Other engine systems can use this handle to interact
  // with SDL or create platform-specific resources.
  return m_Window;
}

bool Window::GetSizeInPixels(int &width, int &height) const {

  // A valid SDL window is required to retrieve its dimensions.
  if (!m_Window) {
    return false;
  }

  // Retrieve the actual drawable dimensions in physical pixels.
  //
  // These dimensions are important for Vulkan because
  // the swapchain extent must match the drawable surface.
  //
  // On high-DPI displays, pixel dimensions can differ
  // from the logical dimensions passed to SDL_CreateWindow().
  return SDL_GetWindowSizeInPixels(m_Window, &width, &height);
}

// ============================================================
// EVENT HANDLING
// ============================================================

void Window::PollEvents() {

  // SDL events represent interactions with the application,
  // such as keyboard input, mouse input, and window events.
  SDL_Event event;

  // Process all currently pending events.
  //
  // We keep polling until SDL's event queue is empty.
  while (SDL_PollEvent(&event)) {

    // Forward the event to an optional external listener.
    //
    // For example, the editor will use this callback to send
    // SDL events to Dear ImGui's SDL3 backend.
    if (m_EventCallback) {
      m_EventCallback(event);
    }

    // Window still handles its own events independently.
    switch (event.type) {
    case SDL_EVENT_QUIT:
      // The operating system or user requested application shutdown.
      m_ShouldClose = true;
      break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      // Check whether the close request belongs to this window.
      if (event.window.windowID == SDL_GetWindowID(m_Window)) {
        m_ShouldClose = true;
      }
      break;

    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
      int width = 0;
      int height = 0;

      SDL_GetWindowSizeInPixels(m_Window, &width, &height);

      std::cout << "[Aether] SDL framebuffer size changed: " << width << " x "
                << height << '\n';

      m_FramebufferResized = true;
      break;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
      // Only process wheel events belonging to this window.
      if (event.wheel.windowID == SDL_GetWindowID(m_Window)) {
        float direction = 1.0f;

        // Account for inverted scrolling devices.
        if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
          direction = -1.0f;
        }

        m_MouseWheelDelta += event.wheel.y * direction;
      }
      break;
    }
    default:
      break;
    }
  }
}

bool Window::IsKeyDown(SDL_Scancode key) const {
  // SDL maintains the current state of every keyboard key.
  // PollEvents() must be called before querying this state.
  const bool *keyboardState = SDL_GetKeyboardState(nullptr);

  return keyboardState[key];
}

bool Window::IsMouseButtonDown(Uint8 button) const {
  // SDL returns a bitmask representing all currently held mouse buttons.
  const SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);

  // Check whether the requested button is present in that bitmask.
  return (buttons & SDL_BUTTON_MASK(button)) != 0;
}

bool Window::SetRelativeMouseMode(bool enabled) {
  if (!m_Window) {
    return false;
  }

  // Capture mouse movement and hide the cursor when enabled.
  if (!SDL_SetWindowRelativeMouseMode(m_Window, enabled)) {
    std::cerr << "[Aether] Failed to change relative mouse mode: "
              << SDL_GetError() << '\n';
    return false;
  }

  return true;
}

void Window::GetRelativeMouseMotion(float &x, float &y) const {
  // Retrieve the accumulated mouse movement since the previous call.
  // Unlike SDL_GetMouseState(), this returns movement offsets.
  SDL_GetRelativeMouseState(&x, &y);
}

float Window::ConsumeMouseWheelDelta() {
  // Return accumulated scroll movement and reset it.
  const float delta = m_MouseWheelDelta;
  m_MouseWheelDelta = 0.0f;

  return delta;
}

bool Window::ConsumeFramebufferResized() {
  // Return the current resize state, then reset it.
  //
  // This makes the notification a one-time event rather than
  // a flag that remains true forever.
  const bool resized = m_FramebufferResized;
  m_FramebufferResized = false;

  return resized;
}

// ============================================================
// WINDOW STATE
// ============================================================

bool Window::ShouldClose() const {

  // The application should stop running if:
  //
  // 1. A quit event was received.
  // 2. Window creation failed and no valid window exists.
  //
  // The application main loop uses this method to determine
  // when it should terminate.
  return m_ShouldClose || m_Window == nullptr;
}

void Window::SetEventCallback(std::function<void(const SDL_Event &)> callback) {
  // Store the callback provided by the application
  //
  // If the callback is empty, event forwarding is disabled.
  m_EventCallback = callback;
}

} // namespace Aether
