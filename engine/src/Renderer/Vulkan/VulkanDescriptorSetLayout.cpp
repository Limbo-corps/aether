#include <Aether/Renderer/Vulkan/VulkanDescriptorSetLayout.hpp>

#include <iostream>

namespace Aether {
VulkanDescriptorSetLayout::~VulkanDescriptorSetLayout() { Destroy(); }

bool VulkanDescriptorSetLayout::Create(
    VkDevice device,
    const std::vector<VkDescriptorSetLayoutBinding> &bindings) {
  // A valid logical device is required to create Vulkan resources.
  if (device == VK_NULL_HANDLE) {
    std::cerr << "[VulkanDescriptorSetLayout] Invalid Vulkan device.\n";
    return false;
  }

  // Avoid retaining an old descriptor set layout.
  Destroy();

  // Describe the descriptor set layout.
  VkDescriptorSetLayoutCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;

  // Number of resource bindings in this layout.
  createInfo.bindingCount = static_cast<uint32_t>(bindings.size());

  // Description of each binding.
  createInfo.pBindings = bindings.empty() ? nullptr : bindings.data();

  // Create the Vulkan descriptor set layout.
  if (vkCreateDescriptorSetLayout(device, &createInfo, nullptr,
                                  &m_DescriptorSetLayout) != VK_SUCCESS) {
    std::cerr << "[VulkanDescriptorSetLayout] "
              << "Failed to create descriptor set layout.\n";

    return false;
  }

  // Store the device because it is required during destruction.
  m_Device = device;

  std::cout << "[VulkanDescriptorSetLayout] Created successfully.\n";

  return true;
}

void VulkanDescriptorSetLayout::Destroy() {
  // Descriptor set layouts must be destroyed before their device.
  if (m_DescriptorSetLayout != VK_NULL_HANDLE) {
    vkDestroyDescriptorSetLayout(m_Device, m_DescriptorSetLayout, nullptr);

    m_DescriptorSetLayout = VK_NULL_HANDLE;
  }

  m_Device = VK_NULL_HANDLE;
}
} // namespace Aether
