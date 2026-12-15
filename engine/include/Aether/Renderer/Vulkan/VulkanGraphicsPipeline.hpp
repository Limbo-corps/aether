#pragma once

#include <vulkan/vulkan.h>

namespace Aether {
class VulkanGraphicsPipeline {
public:
  struct Options {
    bool useVertexInput = true;
    bool depthTestEnable = true;
    bool depthWriteEnable = true;
    VkCompareOp depthCompareOp = VK_COMPARE_OP_LESS;
    bool blendEnable = false;
  };

  VulkanGraphicsPipeline() = default;
  ~VulkanGraphicsPipeline();

  VulkanGraphicsPipeline(const VulkanGraphicsPipeline &) = delete;
  VulkanGraphicsPipeline &operator=(const VulkanGraphicsPipeline &) = delete;

  // Create a graphics pipeline using the supplied shaders,
  // pipeline layout, and swapchain image format.
  bool Create(VkDevice device, VkPipelineLayout pipelineLayout,
              VkShaderModule vertexShader, VkShaderModule fragmentShader,
              VkFormat colorFormat, VkFormat depthFormat);

  bool Create(VkDevice device, VkPipelineLayout pipelineLayout,
              VkShaderModule vertexShader, VkShaderModule fragmentShader,
              VkFormat colorFormat, VkFormat depthFormat,
              const Options &options);

  // Destroy the graphics pipeline.
  void Destroy();

  VkPipeline GetHandle() const { return m_Pipeline; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;
  VkPipeline m_Pipeline = VK_NULL_HANDLE;
};
} // namespace Aether
