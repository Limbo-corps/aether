#pragma once

#include <vulkan/vulkan.h>

namespace Aether {

class VulkanDescriptorPool {
public:
  VulkanDescriptorPool() = default;
  ~VulkanDescriptorPool();

  // Descriptor pools own the descriptor sets allocated from them.
  VulkanDescriptorPool(const VulkanDescriptorPool &) = delete;
  VulkanDescriptorPool &operator=(const VulkanDescriptorPool &) = delete;
  // Creates a pool capable of allocating the requested
  // number of uniform-buffer descriptors.
  bool Create(VkDevice device, uint32_t maxSets, uint32_t uniformBufferCount);

  // Allocates one descriptor set using the supplied layout.
  bool Allocate(VkDescriptorSetLayout layout, VkDescriptorSet &descriptorSet);

  // Destroys the pool and implicitly frees its descriptor sets.
  void Destroy();

  VkDescriptorPool GetHandle() const { return m_DescriptorPool; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;
  VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
};
} // namespace Aether
