
#pragma once

#include <vulkan/vulkan.h>

namespace Aether {
class VulkanBuffer {
public:
  VulkanBuffer() = default;
  ~VulkanBuffer();

  // Vulkan resources should not be copied because they have unique ownership.
  VulkanBuffer(const VulkanBuffer &) = delete;
  VulkanBuffer &operator=(const VulkanBuffer &) = delete;

  // Creates a Vulkan buffer and allocates memory for it.
  bool Create(VkPhysicalDevice physicalDevice, VkDevice device,
              VkDeviceSize size, VkBufferUsageFlags usage,
              VkMemoryPropertyFlags memoryProperties);

  // Releases the buffer and its allocated memory.
  void Destroy();

  // Copies CPU data into the buffer.
  bool CopyData(const void *data, VkDeviceSize size);

  // Returns the underlying Vulkan buffer handle.
  VkBuffer GetHandle() const { return m_Buffer; }

  // Returns the buffer's allocated size.
  VkDeviceSize GetSize() const { return m_Size; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;

  VkBuffer m_Buffer = VK_NULL_HANDLE;
  VkDeviceMemory m_Memory = VK_NULL_HANDLE;

  VkDeviceSize m_Size = 0;
};
} // namespace Aether
