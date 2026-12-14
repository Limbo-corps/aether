#pragma once

#include <Aether/Platform/Window.hpp>
#include <Aether/Scene/Scene.hpp>
#include <AetherEditor/UI/EditorContext.hpp>
#include <AetherEditor/UI/EditorPanelManager.hpp>
#include <IconsFontAwesome6.h>

namespace Aether {

class EditorUI {
public:
  EditorUI() = default;
  ~EditorUI() = default;

  EditorUI(const EditorUI &) = delete;
  EditorUI &operator=(const EditorUI &) = delete;

  // Initialize the ImGui context and platform backend.
  bool Initialize(Window &window);

  // Forward SDL events to the ImGui platform backend.
  void ProcessEvent(const SDL_Event &event);

  void SetSceneTexture(ImTextureID texture) {
    m_Context.sceneTexture = texture;
  }

  void SetScene(Scene *scene) { m_Context.scene = scene; }
  EditorContext &GetContext() { return m_Context; }

  // Begin a new ImGui frame.
  void BeginFrame();

  // Construct the editor interface and render active panels.
  void BuildInterface();

  // Release ImGui resources.
  void Shutdown();

private:
  // Shared state used by all active editor panels.
  EditorContext m_Context;

  // Owns the panel registry and all currently active panel instances.
  // EditorUI delegates panel creation, rendering and closing to it.
  EditorPanelManager m_PanelManager;

  bool m_Initialized = false;
};

} // namespace Aether
