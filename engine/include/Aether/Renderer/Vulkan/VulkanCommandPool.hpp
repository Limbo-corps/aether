#pragma once

#include <vulkan/vulkan.h>

namespace Aether {

class VulkanCommandPool {
public:
  // Starts we no Vulkan resources allocated.
  VulkanCommandPool() = default;

  // Releases the command pool.
  // The logical device must remain alive until this destructor runs.
  ~VulkanCommandPool();

  // Command pools are Vulkan resources and must not be copied.
  VulkanCommandPool(const VulkanCommandPool &) = delete;
  VulkanCommandPool &operator=(const VulkanCommandPool &) = delete;

  // Creates a command pool for the specified queue family.
  //
  // device:
  //   The logical device that owns this command pool.
  //
  // queueFamilyIndex:
  //   The graphics queue family that will execute our command buffers.
  bool Initialize(VkDevice device, uint32_t queueFamilyIndex);

  // Returns the underlying Vulkan command pool handle.
  VkCommandPool GetHandle() const;

  // Indicates whether command pool creation succeeded.
  bool IsComplete() const;

private:
  // The logical device is not owned by this class.
  // It is retained because vkDestroyCommandPool requires it.
  VkDevice m_Device = VK_NULL_HANDLE;

  // The command pool owns command buffers allocated from it.
  VkCommandPool m_CommandPool = VK_NULL_HANDLE;

  bool m_IsComplete = false;
};

} // namespace Aether
