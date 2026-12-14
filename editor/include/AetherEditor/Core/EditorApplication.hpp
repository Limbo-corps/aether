#pragma once

#include <Aether/Core/Time.hpp>
#include <Aether/Platform/Window.hpp>
#include <Aether/Scene/CameraController.hpp>
#include <AetherEditor/Renderer/EditorRenderer.hpp>
#include <AetherEditor/UI/EditorUI.hpp>
#include <optional>

namespace Aether {
class EditorApplication {
public:
  EditorApplication() = default;
  ~EditorApplication() = default;

  // Copying an application instance is not allowed.
  EditorApplication(const EditorApplication &) = delete;
  EditorApplication &operator=(const EditorApplication &) = delete;

  // Starts the Editor
  void Run();

private:
  // Creates and Initializes the Editor window.
  bool Initialize();

  // Processes one iteration of the editor loop.
  void Update();

  // Releases editor resources.
  void Shutdown();

private:
  // The editor owns its own window
  std::optional<Window> m_Window;
  // The editor owns the active scene and its entities.
  Scene m_Scene;
  CameraController m_CameraController;

  // Manages the Dear ImGui context and SDL3 platform backend.
  EditorUI m_EditorUI;

  EditorRenderer m_EditorRenderer;
  bool m_Running = false;
};
} // namespace Aether
