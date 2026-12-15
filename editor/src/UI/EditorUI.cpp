#include <Aether/Platform/Window.hpp>
#include <AetherEditor/UI/EditorUI.hpp>

#include <AetherEditor/UI/Panels/ConsolePanel.hpp>
#include <AetherEditor/UI/Panels/HierarchyPanel.hpp>
#include <AetherEditor/UI/Panels/InspectorPanel.hpp>
#include <AetherEditor/UI/Panels/ScenePanel.hpp>
#include <IconsFontAwesome6.h>
#include <ImGuizmo.h>

// Dear ImGui core and internal docking APIs.
#include <imgui.h>
#include <imgui_internal.h>

// SDL3 platform backend connects ImGui to our application window
// and translates SDL input events into ImGui input events.
#include <imgui_impl_sdl3.h>

#include <iostream>
#include <memory>
#include <string>

namespace Aether {

namespace {

// Constructs the initial docking arrangement for the editor.
//
// DockBuilder is used only when the dockspace is empty. Once users
// rearrange their panels, their customized layout is preserved.
void BuildDefaultLayout(ImGuiID dockspaceId) {
  ImGuiDockNode *rootNode = ImGui::DockBuilderGetNode(dockspaceId);

  if (rootNode == nullptr || rootNode->ChildNodes[0] != nullptr ||
      rootNode->ChildNodes[1] != nullptr) {
    return;
  }

  ImGui::DockBuilderRemoveNode(dockspaceId);

  ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);

  ImGui::DockBuilderSetNodeSize(dockspaceId, ImGui::GetMainViewport()->Size);

  ImGuiID leftNode;
  ImGuiID rightNode;
  ImGuiID bottomNode;
  ImGuiID centerNode;

  // Reserve the left side for the scene hierarchy.
  ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Left, 0.20f, &leftNode,
                              &centerNode);

  // Reserve the right side for the inspector.
  ImGui::DockBuilderSplitNode(centerNode, ImGuiDir_Right, 0.25f, &rightNode,
                              &centerNode);

  // Reserve the bottom section for the console.
  ImGui::DockBuilderSplitNode(centerNode, ImGuiDir_Down, 0.25f, &bottomNode,
                              &centerNode);

  // DockBuilder requires the complete ImGui window names.
  // The ### suffix provides the stable ID used by the panel manager.
  ImGui::DockBuilderDockWindow("Hierarchy###aether.hierarchy", leftNode);

  ImGui::DockBuilderDockWindow("Inspector###aether.inspector", rightNode);

  ImGui::DockBuilderDockWindow("Scene View###aether.scene", centerNode);

  ImGui::DockBuilderDockWindow("Console###aether.console", bottomNode);

  ImGui::DockBuilderFinish(dockspaceId);
}

} // namespace

bool EditorUI::Initialize(Window &window) {
  std::cout << "[EditorUI] Initializing...\n";

  // Verify that the compiled ImGui library and header versions match.
  IMGUI_CHECKVERSION();

  // Create the global ImGui context.
  //
  // The context owns the state of the entire UI, including:
  //   - ImGui windows and their positions.
  //   - Input state and mouse/keyboard interactions.
  //   - Widget state and rendering data.
  //   - Docking information and viewport configuration.
  //
  // ImGui widgets and backend functions require an active context.
  ImGui::CreateContext();

  ImGuiIO &io = ImGui::GetIO();

  // ------------------------------------------------------------
  // FONT CONFIGURATION
  // ------------------------------------------------------------

  // Load the base font from an actual TTF file.
  // Avoid AddFontDefault() and its font-selection heuristic.
  const std::string baseFontPath =
      std::string(AETHER_EDITOR_FONT_DIR) + "/AetherSans.ttf";

  ImFont *baseFont = io.Fonts->AddFontFromFileTTF(baseFontPath.c_str(), 16.0f);

  if (baseFont == nullptr) {
    std::cerr << "[EditorUI] Failed to load base font: " << baseFontPath
              << '\n';

    ImGui::DestroyContext();
    return false;
  }

  // Merge Font Awesome Solid glyphs into the base font.
  ImFontConfig iconConfig{};
  iconConfig.MergeMode = true;
  iconConfig.PixelSnapH = true;

  static const ImWchar iconRanges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};

  const std::string iconFontPath =
      std::string(AETHER_EDITOR_FONT_DIR) + "/fa-solid-900.ttf";

  if (io.Fonts->AddFontFromFileTTF(iconFontPath.c_str(), 16.0f, &iconConfig,
                                   iconRanges) == nullptr) {

    std::cerr << "[EditorUI] Failed to load Font Awesome: " << iconFontPath
              << '\n';

    ImGui::DestroyContext();
    return false;
  }

  std::cout << "[EditorUI] Base font and Font Awesome loaded.\n";

  // Enable docking so editor panels can be rearranged and combined
  // inside the main application window.
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

  // Apply the default dark theme.
  ImGui::StyleColorsDark();

  // Initialize the SDL3 platform backend.
  //
  // This connects ImGui to the existing SDL window and allows it
  // to receive mouse, keyboard, and window-related events.
  //
  // The Vulkan rendering backend is initialized separately by
  // EditorRenderer because UI input and UI rendering have
  // different responsibilities.
  if (!ImGui_ImplSDL3_InitForVulkan(window.GetNativeWindow())) {
    std::cerr << "[EditorUI] Failed to initialize SDL3 backend.\n";

    ImGui::DestroyContext();
    return false;
  }

  // Registering a panel makes its factory available to the manager.
  // No panel instance is created until OpenPanel() is called.
  m_PanelManager.RegisterPanel("aether.hierarchy", "General", "Hierarchy", [] {
    return std::make_unique<HierarchyPanel>();
  });

  m_PanelManager.RegisterPanel("aether.scene", "General", "Scene",
                               [] { return std::make_unique<ScenePanel>(); });

  m_PanelManager.RegisterPanel("aether.inspector", "General", "Inspector", [] {
    return std::make_unique<InspectorPanel>();
  });

  m_PanelManager.RegisterPanel("aether.console", "General", "Console",
                               [] { return std::make_unique<ConsolePanel>(); });

  // These four panels form the initial editor workspace.
  // Users can close them and reopen them through the Window menu.
  m_PanelManager.OpenPanel("aether.hierarchy");
  m_PanelManager.OpenPanel("aether.scene");
  m_PanelManager.OpenPanel("aether.inspector");
  m_PanelManager.OpenPanel("aether.console");

  m_Initialized = true;

  std::cout << "[EditorUI] Initialization complete.\n";

  return true;
}

void EditorUI::ProcessEvent(const SDL_Event &event) {
  if (!m_Initialized) {
    return;
  }

  // Forward SDL events to ImGui before the application processes
  // the next frame.
  //
  // The backend converts SDL events into ImGui input events.
  // ImGui uses these events to update its internal input state
  // and determine which widgets should respond to user interaction.
  ImGui_ImplSDL3_ProcessEvent(&event);
}

void EditorUI::BeginFrame() {
  if (!m_Initialized) {
    return;
  }

  // Prepare the SDL3 backend for a new frame.
  //
  // This updates platform-related information such as mouse
  // position, display size, and input state.
  ImGui_ImplSDL3_NewFrame();

  // During camera navigation, prevent ImGui from seeing
  // the mouse cursor or any pressed mouse buttons.
  //
  // This prevents accidental interaction with the Hierarchy,
  // Inspector, toolbar, and other editor panels.
  if (m_Context.cameraFreeRoamActive) {
    ImGuiIO &io = ImGui::GetIO();

    // Move the virtual ImGui cursor outside the application.
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);

    // Release all mouse buttons from ImGui's perspective.
    // SDL still tracks the real RMB state for CameraController.
    for (int button = 0; button < ImGuiMouseButton_COUNT; ++button) {
      io.AddMouseButtonEvent(button, false);
    }
  }

  // Start a new ImGui frame. All widgets and editor panels
  // must be submitted between NewFrame() and Render().
  ImGui::NewFrame();

  ImGuizmo::BeginFrame();
}

void EditorUI::BuildInterface() {
  if (!m_Initialized) {
    return;
  }

  // The main menu bar provides access to editor-level commands.
  // Individual panel windows are managed separately by the panel manager.
  if (ImGui::BeginMainMenuBar()) {
    m_PanelManager.DrawWindowMenu();

    ImGui::EndMainMenuBar();
  }

  // Create a dockspace that fills the main application viewport.
  //
  // Individual editor panels can be docked, split, or rearranged
  // within this area.
  const ImGuiID dockspaceId =
      ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

  // Construct the initial panel arrangement if the dockspace
  // does not already contain a saved or customized layout.
  BuildDefaultLayout(dockspaceId);

  // The manager handles the ImGui window lifecycle and renders
  // every currently active panel using the same shared context.
  m_PanelManager.RenderPanels(m_Context);

  // Finalize the current ImGui frame.
  //
  // Render() processes the submitted widgets and generates
  // ImDrawData, which EditorRenderer later submits to Vulkan.
  ImGui::Render();
}

void EditorUI::Shutdown() {
  if (!m_Initialized) {
    return;
  }

  // Shut down the SDL3 backend before destroying the ImGui context.
  // The backend maintains state associated with that context.
  ImGui_ImplSDL3_Shutdown();

  // Release the global ImGui context and its associated UI state.
  ImGui::DestroyContext();

  m_Initialized = false;

  std::cout << "[EditorUI] Shutdown complete.\n";
}

} // namespace Aether
