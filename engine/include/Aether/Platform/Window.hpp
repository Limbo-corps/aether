
#pragma once

// SDL3 provides the window creation, event handling,
// and platform-specific window management functionality.
#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

#include <functional>
#include <string>

namespace Aether {

class Window {
public:
  // ------------------------------------------------------------
  // CONSTRUCTION AND DESTRUCTION
  // ------------------------------------------------------------

  // Creates a window with the specified title and dimensions.
  //
  // width and height represent the requested logical window size.
  // The actual drawable pixel dimensions can be retrieved using
  // GetSizeInPixels().
  Window(const std::string &title, int width, int height);

  // Destroys the SDL window and shuts down SDL.
  ~Window();

  // A window owns an SDL_Window resource.
  // Copying the object could result in multiple objects attempting
  // to destroy the same window, so copying is disabled.
  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

  // ------------------------------------------------------------
  // WINDOW ACCESSORS
  // ------------------------------------------------------------

  // Returns the underlying SDL window handle.
  //
  // This is useful when another subsystem needs native window
  // access, for example when creating a Vulkan surface.
  SDL_Window *GetNativeWindow() const;

  // Retrieves the actual drawable dimensions in physical pixels.
  //
  // Vulkan uses these dimensions when creating the swapchain.
  // Logical window dimensions and pixel dimensions can differ
  // on displays with high-DPI scaling.
  //
  // Returns false if the window is not valid or SDL cannot
  // retrieve its pixel dimensions.
  bool GetSizeInPixels(int &width, int &height) const;

  // ------------------------------------------------------------
  // EVENT HANDLING
  // ------------------------------------------------------------

  // Optional callback invoked for every SDL event.
  //
  // The editor uses this to forward events to Dear ImGui.
  // Other applications, such as the sandbox, can leave it unset.
  void SetEventCallback(std::function<void(const SDL_Event &)> callback);

  // Processes pending SDL events.
  //
  // This should be called regularly inside the application's
  // main loop so the window can respond to user input and
  // operating-system events.
  void PollEvents();

  // Returns whether the specified keyboard key is currently held down.
  bool IsKeyDown(SDL_Scancode key) const;

  // Returns whether the specified mouse button is currently held.
  bool IsMouseButtonDown(Uint8 button) const;

  // Enables or disables relative mouse mode.
  // When enabled, SDL captures mouse movement and hides the cursor.
  bool SetRelativeMouseMode(bool enabled);

  // Retrieves mouse movement since the previous call.
  // Values are relative offsets, not absolute screen coordinates.
  void GetRelativeMouseMotion(float &x, float &y) const;

  // Returns the accumulated mouse-wheel movement and resets it.
  // Positive values indicate scrolling upward.
  float ConsumeMouseWheelDelta();

  // Returns whether the drawable pixel dimensions have changed.
  //
  // The renderer uses this notification to determine when
  // the Vulkan swapchain needs to be recreated.
  bool ConsumeFramebufferResized();

  // Indicates whether the window should close.
  //
  // Returns true when:
  // - The user has requested that the window close.
  // - The underlying SDL window could not be created.
  bool ShouldClose() const;

private:
  // ------------------------------------------------------------
  // WINDOW STATE
  // ------------------------------------------------------------

  // Pointer to the SDL window owned by this object.
  //
  // nullptr indicates that window creation failed or that
  // no valid window currently exists.
  SDL_Window *m_Window = nullptr;

  // Tracks whether an SDL quit event has been received.
  bool m_ShouldClose = false;

  // Tracks whether the drawable pixel dimensions have changed.
  bool m_FramebufferResized = false;

  // Accumulates mouse-wheel movement between frames.
  float m_MouseWheelDelta = 0.0f;

  // Optional event listener.
  // Empty when no external subsystem needs SDL events.
  std::function<void(const SDL_Event &)> m_EventCallback;
};

} // namespace Aether
