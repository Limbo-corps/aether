#include <Aether/Renderer/Vulkan/VulkanQueueFamilies.hpp>

#include <cstdint>
#include <iostream>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

bool VulkanQueueFamilies::Find(VkPhysicalDevice device, VkSurfaceKHR surface) {
  m_GraphicsFamily.reset();
  m_ComputeFamily.reset();
  m_TransferFamily.reset();
  m_PresentFamily.reset();
  // 1. Retrive the available queue families.
  uint32_t queueFamilyCount = 0;

  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

  if (queueFamilyCount == 0) {
    std::cerr << "[Aether] No queue families found.\n";
    return false;
  }

  std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);

  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                           queueFamilies.data());

  // 2. Inspect every Queue families.
  for (uint32_t i = 0; i < queueFamilyCount; i++) {
    const auto &queueFamily = queueFamilies[i];

    if (queueFamily.queueCount == 0) {
      continue;
    }

    const VkQueueFlags flags = queueFamily.queueFlags;

    VkBool32 presentSupport = VK_FALSE;

    VkResult presentResult = vkGetPhysicalDeviceSurfaceSupportKHR(
        device, i, surface, &presentSupport);

    if (presentResult != VK_SUCCESS) {
      std::cerr << "[Aether] Failed to query presentation support.\n";
      return false;
    }

    if (presentSupport && !m_PresentFamily.has_value()) {
      m_PresentFamily = i;
    }

    std::cout << "[Aether] Queue Family " << i << ": ";

    if (flags & VK_QUEUE_GRAPHICS_BIT) {
      std::cout << "GRAPHICS ";
      if (!m_GraphicsFamily.has_value()) {
        m_GraphicsFamily = i;
      }
    }

    if (flags & VK_QUEUE_COMPUTE_BIT) {
      std::cout << "COMPUTE ";

      // Prefer a dedicated compute family
      if (!m_ComputeFamily.has_value()) {
        m_ComputeFamily = i;
      }

      if (!(flags & VK_QUEUE_GRAPHICS_BIT)) {
        m_ComputeFamily = i;
      }
    }

    if (flags & VK_QUEUE_TRANSFER_BIT) {
      std::cout << "TRANSFER ";

      // Prefer a dedicated transfer family.
      if (!m_TransferFamily.has_value()) {
        m_TransferFamily = i;
      }

      if (!(flags & VK_QUEUE_GRAPHICS_BIT) && !(flags & VK_QUEUE_COMPUTE_BIT)) {
        m_TransferFamily = i;
      }
    }

    std::cout << "| Queue Count: " << queueFamily.queueCount << '\n';
  }

  // 3. Check if graphics support is available.
  if (!m_GraphicsFamily.has_value()) {
    std::cerr << "[Aether] No graphics queue family found.\n";
    return false;
  }

  // Graphics queues support transfer operations.
  if (!m_TransferFamily.has_value()) {
    m_TransferFamily = m_GraphicsFamily;
  }

  // Verify required queue families.
  if (!IsComplete()) {
    std::cerr << "[Aether] Required queue families unavailable.\n";
    return false;
  }

  // Print selected queue families.
  std::cout << "\n[Aether] Selected Queue Families:\n";

  std::cout << "  Graphics: " << *m_GraphicsFamily << '\n';

  if (m_ComputeFamily.has_value()) {
    std::cout << "  Compute:  " << *m_ComputeFamily << '\n';
  } else {
    std::cout << "  Compute:  Not available\n";
  }

  std::cout << "  Transfer: " << *m_TransferFamily << '\n';
  std::cout << "  Present:  " << *m_PresentFamily << '\n';

  return true;
}

bool VulkanQueueFamilies::IsComplete() const {
  return m_GraphicsFamily.has_value() && m_PresentFamily.has_value();
}

std::optional<uint32_t> VulkanQueueFamilies::GetGraphicsFamily() const {
  return m_GraphicsFamily;
}

std::optional<uint32_t> VulkanQueueFamilies::GetComputeFamily() const {
  return m_ComputeFamily;
}

std::optional<uint32_t> VulkanQueueFamilies::GetTransferFamily() const {
  return m_TransferFamily;
}

std::optional<uint32_t> VulkanQueueFamilies::GetPresentFamily() const {
  return m_PresentFamily;
}

} // namespace Aether
