#include <Aether/Renderer/Vulkan/VulkanPipelineLayout.hpp>

#include <iostream>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanPipelineLayout::~VulkanPipelineLayout() { Destroy(); }

bool VulkanPipelineLayout::Create(
    VkDevice device,
    const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts) {
  // A pipeline layout requires a valid logical device.
  if (device == VK_NULL_HANDLE) {
    std::cerr << "[VulkanPipelineLayout] Invalid Vulkan device.\n";
    return false;
  }

  // Destroy any previously created pipeline layout.
  Destroy();

  // Describe the pipeline layout.
  VkPipelineLayoutCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

  // Attach the descriptor set layouts.
  //
  // Each descriptor set layout defines the resources
  // accessible to a corresponding shader descriptor set.
  createInfo.setLayoutCount =
      static_cast<uint32_t>(descriptorSetLayouts.size());

  createInfo.pSetLayouts =
      descriptorSetLayouts.empty() ? nullptr : descriptorSetLayouts.data();

  // We aren't using push constants yet.
  createInfo.pushConstantRangeCount = 0;
  createInfo.pPushConstantRanges = nullptr;

  // Create the Vulkan pipeline layout.
  if (vkCreatePipelineLayout(device, &createInfo, nullptr, &m_PipelineLayout) !=
      VK_SUCCESS) {
    std::cerr << "[VulkanPipelineLayout] Failed to create pipeline layout.\n";
    return false;
  }

  // Retain the device for resource destruction.
  m_Device = device;

  std::cout << "[VulkanPipelineLayout] Created successfully.\n";

  return true;
}

void VulkanPipelineLayout::Destroy() {
  // Pipeline layouts must be destroyed before their logical device.
  if (m_PipelineLayout != VK_NULL_HANDLE) {
    vkDestroyPipelineLayout(m_Device, m_PipelineLayout, nullptr);

    m_PipelineLayout = VK_NULL_HANDLE;
  }

  m_Device = VK_NULL_HANDLE;
}

} // namespace Aether
