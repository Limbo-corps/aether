#pragma once

#include <vector>
#include <vulkan/vulkan_core.h>
namespace Aether {

class VulkanDescriptorSetLayout {
public:
  VulkanDescriptorSetLayout() = default;
  ~VulkanDescriptorSetLayout();

  // Vulkan Resources must not be copied.
  VulkanDescriptorSetLayout(const VulkanDescriptorSetLayout &) = delete;
  VulkanDescriptorSetLayout &
  operator=(const VulkanDescriptorSetLayout &) = delete;

  // Create a descriptor set layout from the supplied bindings.
  bool Create(VkDevice device,
              const std::vector<VkDescriptorSetLayoutBinding> &bindings);

  // Destroy the descriptor set layout.
  void Destroy();

  // Retrieve the underlying Vulkan Handle.
  VkDescriptorSetLayout GetHandle() const { return m_DescriptorSetLayout; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;

  VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;
};
} // namespace Aether
