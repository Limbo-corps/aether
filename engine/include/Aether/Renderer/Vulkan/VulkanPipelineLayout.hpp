#pragma once

#include <vulkan/vulkan.h>

#include <vector>

namespace Aether {
class VulkanPipelineLayout {
public:
  VulkanPipelineLayout() = default;
  ~VulkanPipelineLayout();

  // Pipeline layouts manage Vulkan resources, so copying is forbidden.
  VulkanPipelineLayout(const VulkanPipelineLayout &) = delete;
  VulkanPipelineLayout &operator=(const VulkanPipelineLayout &) = delete;

  // Create a pipeline layout using descriptor set layouts.
  bool
  Create(VkDevice device,
         const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts = {});

  // Destroy the Vulkan pipeline layout.
  void Destroy();

  // Retrieve the underlying Vulkan handle.
  VkPipelineLayout GetHandle() const { return m_PipelineLayout; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;
  VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
};
} // namespace Aether
