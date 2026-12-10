#pragma once

#include <vulkan/vulkan.h>

namespace Aether {
class VulkanGraphicsPipeline {
public:
  VulkanGraphicsPipeline() = default;
  ~VulkanGraphicsPipeline();

  VulkanGraphicsPipeline(const VulkanGraphicsPipeline &) = delete;
  VulkanGraphicsPipeline &operator=(const VulkanGraphicsPipeline &) = delete;

  // Create a graphics pipeline using the supplied shaders,
  // pipeline layout, and swapchain image format.
  bool Create(VkDevice device, VkPipelineLayout pipelineLayout,
              VkShaderModule vertexShader, VkShaderModule fragmentShader,
              VkFormat colorFormat, VkFormat depthFormat);

  // Destroy the graphics pipeline.
  void Destroy();

  VkPipeline GetHandle() const { return m_Pipeline; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;
  VkPipeline m_Pipeline = VK_NULL_HANDLE;
};
} // namespace Aether
