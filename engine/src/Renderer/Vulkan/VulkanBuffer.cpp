#include <Aether/Renderer/Vulkan/VulkanBuffer.hpp>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <vulkan/vulkan_core.h>

namespace {

// Finds a memory type supported by the physical device that
// satisfies the requested memory properties.
uint32_t FindMemoryType(VkPhysicalDevice physicalDevice,
                        uint32_t memoryTypeBits,
                        VkMemoryPropertyFlags requiredProperties) {
  // Query the physical device's available memory types and heaps.
  VkPhysicalDeviceMemoryProperties memoryProperties{};
  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);

  // Each bit in memoryTypeBits represents a memory type.
  // supported by the buffer.
  for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
    const bool typeSupported = (memoryTypeBits & (1u << i)) != 0;

    // Check whether this memory type has every property we need.
    const bool propertiesSupported =
        (memoryProperties.memoryTypes[i].propertyFlags & requiredProperties) ==
        requiredProperties;

    if (typeSupported && propertiesSupported) {
      return i;
    }
  }

  // No compatible memory type was found.
  return UINT32_MAX;
}
} // namespace

namespace Aether {

VulkanBuffer::~VulkanBuffer() { Destroy(); }

bool VulkanBuffer::Create(VkPhysicalDevice physicalDevice, VkDevice device,
                          VkDeviceSize size, VkBufferUsageFlags usage,
                          VkMemoryPropertyFlags memoryProperties) {
  // Validate the input handles and requested size.
  if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE ||
      size == 0) {
    std::cerr << "[VulkanBuffer] Invalid creation parameters.\n";
    return false;
  }

  // Release any previously allocated buffer resources.
  Destroy();

  // Store the device immediately so Destroy() can clean up
  // partially initialized resources.
  m_Device = device;

  // Describe the buffer we want Vulkan to create.
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;
  bufferInfo.usage = usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  // Create buffer object.
  VkResult result = vkCreateBuffer(device, &bufferInfo, nullptr, &m_Buffer);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Failed to create buffer. " << result << '\n';
    Destroy();
    return false;
  }

  // Query the memory requirements for this buffer.
  VkMemoryRequirements requirements{};
  vkGetBufferMemoryRequirements(device, m_Buffer, &requirements);

  // Find a compatible memory type
  const uint32_t memoryTypeIndex = FindMemoryType(
      physicalDevice, requirements.memoryTypeBits, memoryProperties);

  if (memoryTypeIndex == UINT32_MAX) {
    std::cerr << "No compatible memory type found.\n";
    Destroy();
    return false;
  }

  // Describe the memory allocation.
  VkMemoryAllocateInfo allocationInfo{};
  allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocationInfo.allocationSize = requirements.size;
  allocationInfo.memoryTypeIndex = memoryTypeIndex;

  // Allocate memory for the buffer
  result = vkAllocateMemory(device, &allocationInfo, nullptr, &m_Memory);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Failed to allocate memory. " << result << '\n';
    Destroy();
    return false;
  }

  // Bind the allocated memory to the buffer
  result = vkBindBufferMemory(device, m_Buffer, m_Memory, 0);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Failed to bind buffer memory.\n";
    Destroy();
    return false;
  }

  // Store the Device and logical buffer size for further operations.
  // m_Device = device;
  m_Size = size;

  std::cout << "[VulkanBuffer] Buffer created successfully. Size: " << m_Size
            << " bytes.\n";
  return true;
}

void VulkanBuffer::Destroy() {
  // A buffer must be destroyed before the memory backing it is freed.
  if (m_Buffer != VK_NULL_HANDLE) {
    vkDestroyBuffer(m_Device, m_Buffer, nullptr);
    m_Buffer = VK_NULL_HANDLE;
  }

  // Free the memory allocated for the buffer.
  if (m_Memory != VK_NULL_HANDLE) {
    vkFreeMemory(m_Device, m_Memory, nullptr);
    m_Memory = VK_NULL_HANDLE;
  }

  // Reset the stored state.
  m_Device = VK_NULL_HANDLE;
  m_Size = 0;
}

bool VulkanBuffer::CopyData(const void *data, VkDeviceSize size) {
  // Validate the input and ensure the requested copy fits in the buffer.
  if (data == nullptr || m_Device == VK_NULL_HANDLE ||
      m_Memory == VK_NULL_HANDLE || size == 0 || size > m_Size) {
    std::cerr << "[VulkanBuffer] Invalid data copy parameters.\n";
    return false;
  }

  // Map the buffer's allocated memory into CPU's address space.
  void *mappedMemory = nullptr;

  VkResult result = vkMapMemory(m_Device, m_Memory, 0, size, 0, &mappedMemory);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanBuffer] Failed to map memory. " << result << '\n';
    return false;
  }

  // Copy the supplied CPU data into mapped Vulkan memory.
  std::memcpy(mappedMemory, data, static_cast<size_t>(size));

  // Releases the CPU mapping.
  vkUnmapMemory(m_Device, m_Memory);

  return true;
}

} // namespace Aether
