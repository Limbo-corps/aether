#include <AetherEditor/Core/EditorApplication.hpp>

#include <ImGuizmo.h>
#include <imgui.h>
#include <iostream>
namespace Aether {

// ============================================================
// APPLICATION LIFECYCLE
// ============================================================

void EditorApplication::Run() {

  // Initialize the editor and its required systems.
  if (!Initialize()) {
    std::cerr << "[Aether Editor] Initialization failed.\n";
    Shutdown();
    return;
  }

  // Run the editor until a shutdown request is received.
  m_Running = true;

  while (m_Running) {
    Update();
  }

  // Release resources after the main loop exits.
  Shutdown();
}

// ============================================================
// INITIALIZATION
// ============================================================

bool EditorApplication::Initialize() {

  std::cout << "[Aether Editor] Initializing...\n";

  // Create the editor window.
  m_Window.emplace("Aether Editor", 1600, 900);

  // Verify that SDL successfully created the window.
  if (m_Window->ShouldClose()) {
    m_Window.reset();
    return false;
  }

  Time::Initialize();

  // Give the editor UI access to the application-owned scene.
  m_EditorUI.SetScene(&m_Scene);

  m_EditorRenderer.SetScene(&m_Scene);

  m_EditorRenderer.SetCamera(&m_EditorUI.GetContext().editorCamera);

  // Initialize the editor UI.
  if (!m_EditorUI.Initialize(*m_Window)) {
    std::cerr << "[Aether Editor] Failed to initialize EditorUI.\n";

    m_Window.reset();
    return false;
  }

  if (!m_EditorRenderer.Initialize(*m_Window)) {
    std::cerr << "[Aether Editor] Failed to initialize Editor Renderer.\n";
    return false;
  }

  std::cout << "[Editor] SDL Window ID: "
            << SDL_GetWindowID(m_Window->GetNativeWindow()) << '\n';

  // Forward every SDL event received by Window to EditorUI.
  //
  // The lambda captures this EditorApplication instance.
  m_Window->SetEventCallback(
      [this](const SDL_Event &event) { m_EditorUI.ProcessEvent(event); });

  std::cout << "[Aether Editor] Initialization complete.\n";

  return true;
}

// ============================================================
// MAIN LOOP
// ============================================================

void EditorApplication::Update() {

  // Process window events.
  m_Window->PollEvents();

  // Use the Scene View dimensions recorded during the previous UI frame.
  // Ignore zero-sized dimensions when the panel is minimized or collapsed.
  const glm::vec2 viewportSize = m_EditorUI.GetContext().sceneViewportSize;

  if (viewportSize.x > 0.0f && viewportSize.y > 0.0f) {
    m_EditorRenderer.SetSceneViewportSize(
        static_cast<uint32_t>(viewportSize.x),
        static_cast<uint32_t>(viewportSize.y));
  }

  // Calculate the time elapsed since the previous frame.
  const float deltaTime = Time::Update();

  if (m_Window->ShouldClose()) {
    m_Running = false;
    return;
  }

  // Prepare the Vulkan renderer for a new frame.
  if (!m_EditorRenderer.BeginFrame(*m_Window)) {
    return;
  }

  // Start a new ImGui frame.
  m_EditorUI.BeginFrame();

  // Set the Scene View texture.
  m_EditorUI.SetSceneTexture(m_EditorRenderer.GetSceneTexture());

  // Build the editor interface.
  m_EditorUI.BuildInterface();

  // --------------------------------------------------------
  // EDITOR CAMERA CONTROLS
  // --------------------------------------------------------

  EditorContext &context = m_EditorUI.GetContext();
  const bool gizmoActive = ImGuizmo::IsOver() || ImGuizmo::IsUsing();

  m_CameraController.Update(context.editorCamera, *m_Window, deltaTime,
                            context.sceneViewportHovered, gizmoActive);

  context.cameraFreeRoamActive = m_CameraController.IsMouseLookActive();

  // Submit the generated draw data to Vulkan.
  m_EditorRenderer.DrawFrame(ImGui::GetDrawData());
}

// ============================================================
// SHUTDOWN
// ============================================================

void EditorApplication::Shutdown() {

  std::cout << "[Aether Editor] Shutting down...\n";

  // Stop forwarding events before destroying the UI backend.
  if (m_Window.has_value()) {
    m_Window->SetEventCallback({});
  }

  // Wait for GPU work and shut down the ImGui Vulkan backend.
  // The ImGui context must still exist at this point.
  m_EditorRenderer.Shutdown();

  // Shut down ImGui while its SDL window still exists.
  m_EditorUI.Shutdown();

  // Destroy the SDL window after ImGui has shut down.
  m_Window.reset();

  m_Running = false;
}

} // namespace Aether
