#include <Aether/Renderer/Vulkan/VulkanCommandPool.hpp>

#include <cstdint>
#include <iostream>
#include <sys/types.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanCommandPool::~VulkanCommandPool() {
  // Command Pool own the command buffers allocated from them.
  // Destroying the pool also frees those command buffers.
  if (m_CommandPool != VK_NULL_HANDLE && m_Device != VK_NULL_HANDLE) {
    vkDestroyCommandPool(m_Device, m_CommandPool, nullptr);
  }
}

bool VulkanCommandPool::Initialize(VkDevice device, uint32_t queueFamilyIndex) {

  // A command pool cannot be created without a valid logical device.
  if (device == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Invalid device supplied to command pool.\n";
    return false;
  }

  // Prevent accidental reinitialization of an exisiting pool
  if (m_CommandPool != VK_NULL_HANDLE) {
    std::cerr << "[Aether] Command pool already initialized.\n";
    return false;
  }

  // Store device because Vulkan requires it when destroying the pool.
  m_Device = device;

  // Describe which queue family will execute the command buffers
  // allocated from this pool.
  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = queueFamilyIndex;

  // Create the command pool on the logical device.
  VkResult result =
      vkCreateCommandPool(m_Device, &poolInfo, nullptr, &m_CommandPool);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to create Vulkan command pool. Error: "
              << result << '\n';
    m_Device = VK_NULL_HANDLE;
    return false;
  }

  m_IsComplete = true;

  std::cout << "[Aether] Vulkan command pool created successfully.\n";
  return true;
}

VkCommandPool VulkanCommandPool::GetHandle() const { return m_CommandPool; }

bool VulkanCommandPool::IsComplete() const { return m_IsComplete; }

} // namespace Aether
