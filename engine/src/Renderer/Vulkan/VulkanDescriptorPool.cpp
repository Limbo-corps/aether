
#include <Aether/Renderer/Vulkan/VulkanDescriptorPool.hpp>

#include <iostream>

namespace Aether {
VulkanDescriptorPool::~VulkanDescriptorPool() { Destroy(); }

bool VulkanDescriptorPool::Create(VkDevice device, uint32_t maxSets,
                                  uint32_t uniformBufferCount) {
  // Validate the arguments before creating a Vulkan resource.
  if (device == VK_NULL_HANDLE || maxSets == 0 || uniformBufferCount == 0) {
    std::cerr << "[Aether] Invalid descriptor pool configuration.\n";
    return false;
  }

  // Release any previously created pool.
  Destroy();

  // Describe the type and number of descriptors this pool can allocate.
  //
  // We currently support uniform-buffer descriptors.
  // Later, we can extend this pool to support samplers,
  // storage buffers, and other descriptor types.
  VkDescriptorPoolSize poolSize{};

  poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  poolSize.descriptorCount = uniformBufferCount;

  // Configure the descriptor pool.
  VkDescriptorPoolCreateInfo createInfo{};

  createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;

  // Maximum number of descriptor sets that can be allocated.
  createInfo.maxSets = maxSets;

  // Number of descriptor types described in pPoolSizes.
  createInfo.poolSizeCount = 1;
  createInfo.pPoolSizes = &poolSize;

  // Create the Vulkan descriptor pool.
  VkDescriptorPool descriptorPool = VK_NULL_HANDLE;

  const VkResult result =
      vkCreateDescriptorPool(device, &createInfo, nullptr, &descriptorPool);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to create descriptor pool. "
              << "VkResult: " << result << '\n';
    return false;
  }

  // Store the handles so this class can manage the resource.
  m_Device = device;
  m_DescriptorPool = descriptorPool;

  return true;
}

bool VulkanDescriptorPool::Allocate(VkDescriptorSetLayout layout,
                                    VkDescriptorSet &descriptorSet) {
  // Reset the output handle before attempting allocation.
  descriptorSet = VK_NULL_HANDLE;

  if (m_Device == VK_NULL_HANDLE || m_DescriptorPool == VK_NULL_HANDLE ||
      layout == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Invalid descriptor set allocation request.\n";
    return false;
  }

  // Tell Vulkan which descriptor pool and layout to use.
  VkDescriptorSetAllocateInfo allocateInfo{};

  allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;

  allocateInfo.descriptorPool = m_DescriptorPool;
  allocateInfo.descriptorSetCount = 1;
  allocateInfo.pSetLayouts = &layout;

  // Allocate one descriptor set from the pool.
  const VkResult result =
      vkAllocateDescriptorSets(m_Device, &allocateInfo, &descriptorSet);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to allocate descriptor set. "
              << "VkResult: " << result << '\n';
    return false;
  }

  return true;
}

void VulkanDescriptorPool::Destroy() {
  if (m_Device != VK_NULL_HANDLE && m_DescriptorPool != VK_NULL_HANDLE) {
    // Destroying the pool also frees all descriptor sets
    // allocated from it.
    vkDestroyDescriptorPool(m_Device, m_DescriptorPool, nullptr);
  }

  m_DescriptorPool = VK_NULL_HANDLE;
  m_Device = VK_NULL_HANDLE;
}
} // namespace Aether
