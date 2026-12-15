#pragma once

#include <AetherEditor/UI/EditorContext.hpp>
#include <AetherEditor/UI/Panels/EditorPanel.hpp>

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Aether {

// Manages the lifecycle of editor panels.
//
// The registry stores factories for every panel type available
// in the editor. Active panels are created from these factories
// when requested and destroyed when their windows are closed.
//
// Keeping registration separate from active instances allows
// users to close a panel without removing it from the Window menu.
class EditorPanelManager {
public:
  using PanelFactory = std::function<std::unique_ptr<EditorPanel>()>;

  EditorPanelManager() = default;
  ~EditorPanelManager() = default;

  EditorPanelManager(const EditorPanelManager &) = delete;
  EditorPanelManager &operator=(const EditorPanelManager &) = delete;

  // Register a panel type so it becomes available in the
  // editor's Window menu.
  //
  // menuCategory determines where the panel appears in the menu,
  // while menuLabel is the name displayed to the user.
  void RegisterPanel(std::string id, std::string menuCategory,
                     std::string menuLabel, PanelFactory factory);

  // Create an instance of a registered panel if it is not
  // already open.
  void OpenPanel(const std::string &id);

  // Close and destroy an active panel instance.
  // Its registration remains available for reopening.
  void ClosePanel(const std::string &id);

  // Render all currently active panels using the shared context.
  void RenderPanels(EditorContext &context);

  // Display registered panel types in the editor's Window menu.
  void DrawWindowMenu();

private:
  struct PanelRegistration {
    std::string id;
    std::string menuCategory;
    std::string menuLabel;
    PanelFactory factory;
  };

  // Registrations define which panel types can be created.
  // A vector preserves the order in which menu entries are added.
  std::vector<PanelRegistration> m_RegisteredPanels;

  // Active instances are indexed by their stable panel IDs.
  // Each panel is owned exclusively by the manager.
  std::unordered_map<std::string, std::unique_ptr<EditorPanel>> m_ActivePanels;
};

} // namespace Aether
