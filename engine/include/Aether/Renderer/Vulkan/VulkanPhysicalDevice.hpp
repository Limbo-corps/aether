#pragma once

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace Aether {
class VulkanPhysicalDevice {
public:
  bool Select(VkInstance instance);

  VkPhysicalDevice GetHandle() const;

private:
  VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
};
} // namespace Aether
