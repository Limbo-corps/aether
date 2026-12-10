
#include <Aether/Renderer/Vulkan/VulkanImage.hpp>

#include <cstdint>
#include <iostream>

namespace {

// Finds a physical-device memory type compatible with the image's
// memory requirements and the properties requested by the caller.
uint32_t FindMemoryType(VkPhysicalDevice physicalDevice,
                        uint32_t memoryTypeBits,
                        VkMemoryPropertyFlags requiredProperties) {
  VkPhysicalDeviceMemoryProperties memoryProperties{};

  vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);

  for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
    const bool typeSupported = (memoryTypeBits & (1u << i)) != 0;

    const bool propertiesSupported =
        (memoryProperties.memoryTypes[i].propertyFlags & requiredProperties) ==
        requiredProperties;

    if (typeSupported && propertiesSupported) {
      return i;
    }
  }

  return UINT32_MAX;
}

} // namespace

namespace Aether {

VulkanImage::~VulkanImage() { Destroy(); }

bool VulkanImage::Create(VkPhysicalDevice physicalDevice, VkDevice device,
                         VkExtent2D extent, VkFormat format,
                         VkImageTiling tiling, VkImageUsageFlags usage,
                         VkMemoryPropertyFlags memoryProperties,
                         VkImageAspectFlags aspectFlags) {
  // Validate the supplied Vulkan handles and image configuration.
  if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE ||
      extent.width == 0 || extent.height == 0 ||
      format == VK_FORMAT_UNDEFINED || usage == 0 || aspectFlags == 0) {
    std::cerr << "[VulkanImage] Invalid creation parameters.\n";
    return false;
  }

  // Release any resources from a previous creation.
  Destroy();

  // Store the logical device so partial initialization can be cleaned up.
  m_Device = device;

  // Describe the 2D image we want Vulkan to create.
  VkImageCreateInfo imageInfo{};

  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  imageInfo.imageType = VK_IMAGE_TYPE_2D;
  imageInfo.format = format;

  imageInfo.extent.width = extent.width;
  imageInfo.extent.height = extent.height;
  imageInfo.extent.depth = 1;

  // We currently use one mip level and one array layer.
  imageInfo.mipLevels = 1;
  imageInfo.arrayLayers = 1;

  // No multisampling for this image.
  imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

  // Controls how Vulkan stores the image.
  imageInfo.tiling = tiling;

  // Defines the operations that will use this image.
  imageInfo.usage = usage;

  // This image is currently used by one queue family at a time.
  imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  // Vulkan will transition the image from UNDEFINED before use.
  imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

  VkResult result = vkCreateImage(device, &imageInfo, nullptr, &m_Image);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanImage] Failed to create image. "
              << "VkResult: " << result << '\n';

    Destroy();
    return false;
  }

  // Query the memory requirements of the newly created image.
  VkMemoryRequirements requirements{};

  vkGetImageMemoryRequirements(device, m_Image, &requirements);

  // Find a memory type compatible with this image.
  const uint32_t memoryTypeIndex = FindMemoryType(
      physicalDevice, requirements.memoryTypeBits, memoryProperties);

  if (memoryTypeIndex == UINT32_MAX) {
    std::cerr << "[VulkanImage] No compatible memory type found.\n";

    Destroy();
    return false;
  }

  // Describe the GPU memory allocation.
  VkMemoryAllocateInfo allocationInfo{};

  allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocationInfo.allocationSize = requirements.size;
  allocationInfo.memoryTypeIndex = memoryTypeIndex;

  result = vkAllocateMemory(device, &allocationInfo, nullptr, &m_Memory);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanImage] Failed to allocate image memory. "
              << "VkResult: " << result << '\n';

    Destroy();
    return false;
  }

  // Bind the allocated memory to the image.
  result = vkBindImageMemory(device, m_Image, m_Memory, 0);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanImage] Failed to bind image memory. "
              << "VkResult: " << result << '\n';

    Destroy();
    return false;
  }

  // Create an image view describing how rendering operations
  // will access the underlying image.
  VkImageViewCreateInfo viewInfo{};

  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = m_Image;
  viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = format;

  // Preserve the image's original component ordering.
  viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
  viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

  // Describe which part of the image the view exposes.
  viewInfo.subresourceRange.aspectMask = aspectFlags;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = 1;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = 1;

  result = vkCreateImageView(device, &viewInfo, nullptr, &m_ImageView);

  if (result != VK_SUCCESS) {
    std::cerr << "[VulkanImage] Failed to create image view. "
              << "VkResult: " << result << '\n';

    Destroy();
    return false;
  }

  // Store the image configuration for later use.
  m_Format = format;
  m_Extent = extent;

  std::cout << "[VulkanImage] Image and image view created successfully. "
            << extent.width << " x " << extent.height << '\n';

  return true;
}

void VulkanImage::Destroy() {
  // The image view must be destroyed before its underlying image.
  if (m_ImageView != VK_NULL_HANDLE) {
    vkDestroyImageView(m_Device, m_ImageView, nullptr);
    m_ImageView = VK_NULL_HANDLE;
  }

  // Destroy the image before releasing its backing memory.
  if (m_Image != VK_NULL_HANDLE) {
    vkDestroyImage(m_Device, m_Image, nullptr);
    m_Image = VK_NULL_HANDLE;
  }

  // Release the GPU memory allocation.
  if (m_Memory != VK_NULL_HANDLE) {
    vkFreeMemory(m_Device, m_Memory, nullptr);
    m_Memory = VK_NULL_HANDLE;
  }

  // Reset the stored configuration.
  m_Device = VK_NULL_HANDLE;
  m_Format = VK_FORMAT_UNDEFINED;
  m_Extent = {0, 0};
}

} // namespace Aether
