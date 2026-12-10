#pragma once

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanInstance {
public:
  VulkanInstance();
  ~VulkanInstance();

  VulkanInstance(const VulkanInstance &) = delete;
  VulkanInstance &operator=(const VulkanInstance &) = delete;

  bool Initialize();

  VkInstance GetHandle() const;

private:
  VkInstance m_Instance = VK_NULL_HANDLE;
};

} // namespace Aether
