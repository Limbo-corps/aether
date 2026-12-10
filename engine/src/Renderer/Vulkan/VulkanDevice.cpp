#include <Aether/Renderer/Vulkan/VulkanDevice.hpp>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanDevice::~VulkanDevice() {
  if (m_Device != VK_NULL_HANDLE) {
    vkDestroyDevice(m_Device, nullptr);
    std::cout << "[Aether] Vulkan logical device destroyed.\n";
  }
}

bool VulkanDevice::Initialize(VkPhysicalDevice physicalDevice,
                              const VulkanQueueFamilies &queueFamilies) {

  if (physicalDevice == VK_NULL_HANDLE || !queueFamilies.IsComplete()) {
    std::cerr << "[Aether] Invalid physical device or queue families.\n";
    return false;
  }

  // 1. Collect unique queue family indices.
  std::vector<uint32_t> uniqueQueueFamilies;

  auto addQueueFamily = [&](uint32_t index) {
    if (std::find(uniqueQueueFamilies.begin(), uniqueQueueFamilies.end(),
                  index) == uniqueQueueFamilies.end()) {
      uniqueQueueFamilies.push_back(index);
    }
  };

  addQueueFamily(*queueFamilies.GetGraphicsFamily());
  addQueueFamily(*queueFamilies.GetPresentFamily());

  if (queueFamilies.GetComputeFamily().has_value()) {
    addQueueFamily(*queueFamilies.GetComputeFamily());
  }

  if (queueFamilies.GetTransferFamily().has_value()) {
    addQueueFamily(*queueFamilies.GetTransferFamily());
  }

  // 2. Define queue creation information.
  const float queuePriority = 1.0f;

  std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

  for (uint32_t familyIndex : uniqueQueueFamilies) {
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = familyIndex;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    queueCreateInfos.push_back(queueCreateInfo);
  }

  // 3. Specify required device extensions.
  const std::vector<const char *> deviceExtensions = {
      VK_KHR_SWAPCHAIN_EXTENSION_NAME};

  // 4. Specify physical device features.
  VkPhysicalDeviceFeatures deviceFeatures{};

  // Query Vulkan 1.3 device features.
  //
  // Dynamic Rendering is a Vulkan 1.3 feature, but requesting
  // Vulkan API 1.3 does not automatically enable it.
  VkPhysicalDeviceVulkan13Features supportedVulkan13Features{};
  supportedVulkan13Features.sType =
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

  VkPhysicalDeviceFeatures2 supportedFeatures{};
  supportedFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
  supportedFeatures.pNext = &supportedVulkan13Features;

  // Ask the physical device which features it supports.
  vkGetPhysicalDeviceFeatures2(physicalDevice, &supportedFeatures);

  // We cannot use Dynamic Rendering unless the GPU supports it.
  if (supportedVulkan13Features.dynamicRendering != VK_TRUE) {
    std::cerr << "[Aether] Selected GPU does not support Dynamic Rendering.\n";
    return false;
  }

  std::cout << "[Aether] Dynamic Rendering is supported.\n";

  // 5. Create logical device
  VkDeviceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

  // Enable Vulkan 1.3 features required by the engine.
  VkPhysicalDeviceVulkan13Features enableVulkan13Features{};
  enableVulkan13Features.sType =
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

  // Explicitly enable Dynamic Rendering.
  enableVulkan13Features.dynamicRendering = VK_TRUE;

  // Attach Vulkan 1.3 feature configuration to device creation.
  createInfo.pNext = &enableVulkan13Features;

  createInfo.queueCreateInfoCount =
      static_cast<uint32_t>(queueCreateInfos.size());
  createInfo.pQueueCreateInfos = queueCreateInfos.data();
  createInfo.pEnabledFeatures = &deviceFeatures;
  createInfo.enabledExtensionCount =
      static_cast<uint32_t>(deviceExtensions.size());
  createInfo.ppEnabledExtensionNames = deviceExtensions.data();

  VkResult result =
      vkCreateDevice(physicalDevice, &createInfo, nullptr, &m_Device);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to create Vulkan logical Device. "
              << "VkResult: " << result << '\n';
    return false;
  }

  std::cout << "[Aether] Vulkan logical device created successfully.\n";

  // 6. Retrieve queue handles.
  vkGetDeviceQueue(m_Device, *queueFamilies.GetGraphicsFamily(), 0,
                   &m_GraphicsQueue);

  vkGetDeviceQueue(m_Device, *queueFamilies.GetPresentFamily(), 0,
                   &m_PresentQueue);

  if (queueFamilies.GetComputeFamily().has_value()) {
    vkGetDeviceQueue(m_Device, *queueFamilies.GetComputeFamily(), 0,
                     &m_ComputeQueue);
  }

  if (queueFamilies.GetTransferFamily().has_value()) {
    vkGetDeviceQueue(m_Device, *queueFamilies.GetTransferFamily(), 0,
                     &m_TransferQueue);
  }

  std::cout << "[Aether] Vulkan queues retrived successfully.\n";

  return true;
}

bool VulkanDevice::WaitIdle() const {
  if (m_Device == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Connot wait: logical device is invalid.\n";
    return false;
  }

  const VkResult result = vkDeviceWaitIdle(m_Device);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to wait for device idle. VkResult: " << result
              << '\n';
    return false;
  }

  return true;
}

VkDevice VulkanDevice::GetHandle() const { return m_Device; }

VkQueue VulkanDevice::GetGraphicsQueue() const { return m_GraphicsQueue; }

VkQueue VulkanDevice::GetPresentQueue() const { return m_PresentQueue; }

VkQueue VulkanDevice::GetComputeQueue() const { return m_ComputeQueue; }

VkQueue VulkanDevice::GetTransferQueue() const { return m_TransferQueue; }

} // namespace Aether
