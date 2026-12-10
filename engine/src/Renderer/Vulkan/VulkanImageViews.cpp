
#include <Aether/Renderer/Vulkan/VulkanImageViews.hpp>

#include <iostream>

namespace Aether {

// Image views are created from swapchain images, but they are owned by this
// class. Destroy them before the logical device itself is destroyed.
VulkanImageViews::~VulkanImageViews() {
  // Reuse the same cleanup implementation for both normal
  // application shutdown and explicit swapchain recreation.
  //
  // This avoids maintaining two separate cleanup procedures.
  Destroy();
}

void VulkanImageViews::Destroy() {

  // --------------------------------------------------------
  // 1. DESTROY THE VULKAN IMAGE VIEW HANDLES
  // --------------------------------------------------------

  // An image view is a Vulkan object that describes how an
  // underlying VkImage should be accessed and interpreted.
  //
  // Our image views were created using the swapchain images.
  // They must be destroyed before the swapchain that owns
  // those images is destroyed.
  //
  // We need a valid logical device to destroy Vulkan objects.
  if (m_Device != VK_NULL_HANDLE) {

    // Destroy every image view created by this object.
    for (VkImageView imageView : m_Views) {

      // Only destroy valid handles.
      // This also makes cleanup safe if initialization
      // previously failed partway through.
      if (imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(m_Device, imageView, nullptr);
      }
    }
  }

  // --------------------------------------------------------
  // 2. RESET THE OBJECT'S INTERNAL STATE
  // --------------------------------------------------------

  // The vector stores the handles owned by this object.
  // Clearing it prevents us from retaining stale handles
  // after the corresponding Vulkan objects are destroyed.
  m_Views.clear();

  // The logical device reference is no longer needed.
  // It is non-owning: VulkanImageViews does not destroy VkDevice.
  m_Device = VK_NULL_HANDLE;

  // The object no longer contains a complete set of image views.
  // Initialize() can now be called again for a new swapchain.
  m_IsComplete = false;
}

// Creates one 2D color image view for each swapchain image.
bool VulkanImageViews::Initialize(VkDevice device,
                                  const std::vector<VkImage> &images,
                                  VkFormat imageFormat) {
  // Reject invalid inputs before making any Vulkan calls.
  if (device == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Cannot create image views: invalid device.\n";
    return false;
  }

  if (images.empty()) {
    std::cerr << "[Aether] Cannot create image views: no images supplied.\n";
    return false;
  }

  if (imageFormat == VK_FORMAT_UNDEFINED) {
    std::cerr << "[Aether] Cannot create image views: undefined format.\n";
    return false;
  }

  // Prevent accidental reinitialization and resource leaks.
  if (!m_Views.empty() || m_Device != VK_NULL_HANDLE) {
    std::cerr << "[Aether] Image views have already been initialized.\n";
    return false;
  }

  m_Device = device;
  m_Views.reserve(images.size());

  // Every swapchain image needs its own image view.
  for (VkImage image : images) {
    if (image == VK_NULL_HANDLE) {
      std::cerr << "[Aether] Cannot create image view: invalid image.\n";

      // Release any image views created before this failure.
      Destroy();
      return false;
    }

    VkImageViewCreateInfo createInfo{};

    // Identifies this structure to Vulkan.
    createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;

    // The swapchain image that this view will describe.
    createInfo.image = image;

    // Swapchain images are 2D images.
    createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;

    // Must match the format selected when creating the swapchain.
    createInfo.format = imageFormat;

    // Keep all color channels in their normal order.
    createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    // Specify which part of the image the view exposes.
    // A basic swapchain image has one color aspect, one mip level,
    // and one array layer.
    createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    createInfo.subresourceRange.baseMipLevel = 0;
    createInfo.subresourceRange.levelCount = 1;
    createInfo.subresourceRange.baseArrayLayer = 0;
    createInfo.subresourceRange.layerCount = 1;

    VkImageView imageView = VK_NULL_HANDLE;

    // Create the view using the logical device.
    const VkResult result =
        vkCreateImageView(m_Device, &createInfo, nullptr, &imageView);

    if (result != VK_SUCCESS) {
      std::cerr << "[Aether] Failed to create image view. VkResult: " << result
                << '\n';

      // Vulkan creation can fail partway through the image list.
      // Destroy every view already created to avoid leaking resources.
      Destroy();
      return false;
    }

    m_Views.push_back(imageView);
  }

  m_IsComplete = true;

  std::cout << "[Aether] Created " << m_Views.size()
            << " Vulkan image views successfully.\n";

  return true;
}

// Returns the image-view handles without transferring ownership.
const std::vector<VkImageView> &VulkanImageViews::GetViews() const {
  return m_Views;
}

// Indicates whether all image views were created successfully.
bool VulkanImageViews::IsComplete() const { return m_IsComplete; }

} // namespace Aether
