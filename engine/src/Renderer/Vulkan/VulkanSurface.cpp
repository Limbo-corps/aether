#include <Aether/Renderer/Vulkan/VulkanSurface.hpp>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>
#include <iostream>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanSurface::~VulkanSurface() {
  if (m_Surface != VK_NULL_HANDLE && m_Instance != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);

    std::cout << "[Aether] Vulkan surface destroyed.\n";
  }
}

bool VulkanSurface::Initialize(SDL_Window *window, VkInstance instance) {
  if (!window || instance == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Invalid Window or Vulkan instance";
    return false;
  }

  m_Instance = instance;

  if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &m_Surface)) {
    std::cerr << "[Aether] Failed to create Vulkan surface: " << SDL_GetError()
              << '\n';

    m_Instance = VK_NULL_HANDLE;
    return false;
  }

  std::cout << "[Aether] Vulkan surface created successfully.\n";

  return true;
}

VkSurfaceKHR VulkanSurface::GetHandle() const { return m_Surface; }

} // namespace Aether
