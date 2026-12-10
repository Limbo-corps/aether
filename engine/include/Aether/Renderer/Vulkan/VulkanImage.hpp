

#pragma once

#include <vulkan/vulkan.h>

namespace Aether {

class VulkanImage {
public:
  VulkanImage() = default;
  ~VulkanImage();

  // Vulkan image resources must not be copied because
  // their handles and allocated memory have unique ownership.
  VulkanImage(const VulkanImage &) = delete;
  VulkanImage &operator=(const VulkanImage &) = delete;

  // Creates a 2D image, allocates device memory, binds that
  // memory to the image, and creates an image view.
  bool Create(VkPhysicalDevice physicalDevice, VkDevice device,
              VkExtent2D extent, VkFormat format, VkImageTiling tiling,
              VkImageUsageFlags usage, VkMemoryPropertyFlags memoryProperties,
              VkImageAspectFlags aspectFlags);

  // Destroys the image view, image, and allocated memory.
  void Destroy();

  VkImage GetImage() const { return m_Image; }
  VkImageView GetImageView() const { return m_ImageView; }
  VkFormat GetFormat() const { return m_Format; }
  VkExtent2D GetExtent() const { return m_Extent; }

  bool IsValid() const {
    return m_Image != VK_NULL_HANDLE && m_ImageView != VK_NULL_HANDLE;
  }

private:
  VkDevice m_Device = VK_NULL_HANDLE;

  // Image resource and its associated GPU memory.
  VkImage m_Image = VK_NULL_HANDLE;
  VkDeviceMemory m_Memory = VK_NULL_HANDLE;

  // Describes how shaders and rendering operations access the image.
  VkImageView m_ImageView = VK_NULL_HANDLE;

  VkFormat m_Format = VK_FORMAT_UNDEFINED;
  VkExtent2D m_Extent{0, 0};
};

} // namespace Aether
