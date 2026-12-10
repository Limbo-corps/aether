#pragma once

#include <Aether/Renderer/Vulkan/VulkanQueueFamilies.hpp>

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanDevice {
public:
  VulkanDevice() = default;
  ~VulkanDevice();

  VulkanDevice(const VulkanDevice &) = delete;
  VulkanDevice &operator=(const VulkanDevice &) = delete;

  bool Initialize(VkPhysicalDevice physicalDevice,
                  const VulkanQueueFamilies &queueFamilies);

  // Waits until all previously submitted work on this logical device
  // has completed.
  //
  // Useful before destroying or recreating resources that might
  // still be referenced by GPU operations.
  bool WaitIdle() const;

  VkDevice GetHandle() const;

  VkQueue GetGraphicsQueue() const;
  VkQueue GetPresentQueue() const;
  VkQueue GetComputeQueue() const;
  VkQueue GetTransferQueue() const;

private:
  VkDevice m_Device = VK_NULL_HANDLE;

  VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
  VkQueue m_PresentQueue = VK_NULL_HANDLE;
  VkQueue m_ComputeQueue = VK_NULL_HANDLE;
  VkQueue m_TransferQueue = VK_NULL_HANDLE;
};

} // namespace Aether
