
#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanSurface {
public:
  VulkanSurface() = default;
  ~VulkanSurface();

  VulkanSurface(const VulkanSurface &) = delete;
  VulkanSurface &operator=(const VulkanSurface &) = delete;

  bool Initialize(SDL_Window *window, VkInstance instance);

  VkSurfaceKHR GetHandle() const;

private:
  VkInstance m_Instance = VK_NULL_HANDLE;
  VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
};
} // namespace Aether
