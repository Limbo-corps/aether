#include <AetherEditor/UI/EditorPanelManager.hpp>
#include <imgui.h>

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>

namespace Aether {

void EditorPanelManager::RegisterPanel(std::string id, std::string menuCategory,
                                       std::string menuLabel,
                                       PanelFactory factory) {
  // A Panel must have a stable identifier and a valid factory.
  // Without these, the manager cannot reliably create or track it.
  if (id.empty() || !factory) {
    return;
  }

  // Panel identifiers must be unique because they are used to
  // distinguish registrations and identity active instances.
  auto existing =
      std::find_if(m_RegisteredPanels.begin(), m_RegisteredPanels.end(),
                   [&id](const PanelRegistration &registration) {
                     return registration.id == id;
                   });

  if (existing != m_RegisteredPanels.end()) {
    return;
  }

  m_RegisteredPanels.push_back({std::move(id), std::move(menuCategory),
                                std::move(menuLabel), std::move(factory)});
}

void EditorPanelManager::OpenPanel(const std::string &id) {
  // Opening already active panels should not create another
  // instance. Each registered panel type has at most one instance.
  if (m_ActivePanels.contains(id)) {
    return;
  }

  const auto registration = std::find_if(
      m_RegisteredPanels.begin(), m_RegisteredPanels.end(),
      [&id](const PanelRegistration &entry) { return entry.id == id; });

  // Only registered panel types can be opened.
  if (registration == m_RegisteredPanels.end()) {
    return;
  }

  std::unique_ptr<EditorPanel> panel = registration->factory();

  std::cout << "[PanelManager] Opening panel: " << id << '\n';

  if (!panel) {
    return;
  }

  m_ActivePanels.emplace(id, std::move(panel));
}

void EditorPanelManager::ClosePanel(const std::string &id) {
  // Destorying the active instance does not remove it registration.
  // The panel can therefore be opened again through the Window menu.
  m_ActivePanels.erase(id);
}

void EditorPanelManager::RenderPanels(EditorContext &context) {
  // Iterators allow a panel to be removed safely after its ImGui
  // window has finished rendering and its close button is clicked.
  for (auto iterator = m_ActivePanels.begin();
       iterator != m_ActivePanels.end();) {
    EditorPanel &panel = *iterator->second;

    // The visible title is followed by a stable ImGui identifier.
    // This keeps the window identity independent of its display name.
    const std::string windowName =
        std::string(panel.GetTitle()) + "###" + std::string(panel.GetID());

    bool isOpen = true;

    // ImGui::Begin returns false when a window is collapsed or
    // otherwise not visible. End must still be called in that case.
    const bool isVisible = ImGui::Begin(windowName.c_str(), &isOpen);

    if (isVisible) {
      panel.OnImGuiRender(context);
    }

    ImGui::End();

    if (!isOpen) {
      // The user clicked the window's close button.
      // Erasing the instance leaves its registration untouched.
      iterator = m_ActivePanels.erase(iterator);
    } else {
      ++iterator;
    }
  }
}

void EditorPanelManager::DrawWindowMenu() {
  if (!ImGui::BeginMenu("Window")) {
    return;
  }

  std::unordered_set<std::string> displayedCategories;

  for (const PanelRegistration &registration : m_RegisteredPanels) {
    const std::string &category = registration.menuCategory;

    if (!displayedCategories.insert(category).second) {
      continue;
    }

    if (ImGui::BeginMenu(category.c_str())) {

      for (const PanelRegistration &entry : m_RegisteredPanels) {
        if (entry.menuCategory != category) {
          continue;
        }

        if (ImGui::MenuItem(entry.menuLabel.c_str())) {
          OpenPanel(entry.id);
        }
      }

      ImGui::EndMenu();
    }
  }

  ImGui::EndMenu();
}
} // namespace Aether
