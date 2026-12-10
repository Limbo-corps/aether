#include <Aether/Renderer/Vulkan/VulkanPhysicalDevice.hpp>

#include <cstdint>
#include <iostream>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

bool VulkanPhysicalDevice::Select(VkInstance instance) {
  // 1. Find number of available physical devices.
  uint32_t deviceCount = 0;

  VkResult result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

  if (result != VK_SUCCESS || deviceCount == 0) {
    std::cerr << "[Aether] No Vulkan-compatible GPUs found.\n";
    return false;
  }

  // 2. Retrive all physical devices.
  std::vector<VkPhysicalDevice> devices(deviceCount);

  result = vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to enumerate physical devices.\n";
    return false;
  }

  std::cout << "[Aether] Found " << deviceCount << " Vulkan devices(s).\n";

  VkPhysicalDevice fallbackDevice = VK_NULL_HANDLE;

  // 3. Inspect each device.
  for (const auto &device : devices) {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(device, &properties);

    std::cout << "\nGPU: " << properties.deviceName << "\n";

    std::cout << "  Type: ";

    switch (properties.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
      std::cout << "Discrete GPU";
      break;

    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
      std::cout << "Integrated GPU";
      break;

    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
      std::cout << "Virtual GPU";
      break;

    case VK_PHYSICAL_DEVICE_TYPE_CPU:
      std::cout << "CPU";
      break;

    default:
      std::cout << "Other";
      break;
    }

    std::cout << "\n  Vulkan API: "
              << VK_API_VERSION_MAJOR(properties.apiVersion) << "."
              << VK_API_VERSION_MINOR(properties.apiVersion) << "."
              << VK_API_VERSION_PATCH(properties.apiVersion) << "\n";

    // 4. Prefer a Discrete GPU.
    if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
      m_PhysicalDevice = device;
      break;
    }

    // keep the available device as a fallback.
    if (fallbackDevice == VK_NULL_HANDLE) {
      fallbackDevice = device;
    }
  }

  // 5. Use fallback if no Discrete GPU was found.
  if (m_PhysicalDevice == VK_NULL_HANDLE) {
    m_PhysicalDevice = fallbackDevice;
  }

  if (m_PhysicalDevice == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Failed to select a physical device.\n";
    return false;
  }

  VkPhysicalDeviceProperties selectedProperties{};
  vkGetPhysicalDeviceProperties(m_PhysicalDevice, &selectedProperties);

  std::cout << "\n[Aether] Selected GPU: " << selectedProperties.deviceName
            << "\n";

  return true;
}

VkPhysicalDevice VulkanPhysicalDevice::GetHandle() const {
  return m_PhysicalDevice;
}

} // namespace Aether
