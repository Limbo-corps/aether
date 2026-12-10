#include <Aether/Renderer/Vulkan/VulkanSwapchain.hpp>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vulkan/vulkan_core.h>

namespace Aether {

// The destructor releases the swapchain resource if it still exists.
//
// We reuse Destroy() so normal application shutdown and explicit
// swapchain recreation follow exactly the same cleanup procedure.
VulkanSwapchain::~VulkanSwapchain() { Destroy(); }

// ------------------------------------------------------------
// RESOURCE CLEANUP
// ------------------------------------------------------------

void VulkanSwapchain::Destroy() {

  // ----------------------------------------------------------
  // 1. DESTROY THE VULKAN SWAPCHAIN
  // ----------------------------------------------------------

  // A swapchain is a Vulkan resource created using a logical device.
  //
  // We need the same logical device that created this swapchain
  // when calling vkDestroySwapchainKHR().
  //
  // Both handles must be valid before attempting destruction.
  if (m_Swapchain != VK_NULL_HANDLE && m_Device != VK_NULL_HANDLE) {

    // Destroy the swapchain and release its associated resources.
    //
    // The swapchain owns the VkImage objects retrieved through
    // vkGetSwapchainImagesKHR(). Vulkan manages their lifetime,
    // so we must never destroy those images individually.
    vkDestroySwapchainKHR(m_Device, m_Swapchain, nullptr);

    std::cout << "[Aether] Vulkan swapchain destroyed.\n";
  }

  // ----------------------------------------------------------
  // 2. CLEAR SWAPCHAIN IMAGE REFERENCES
  // ----------------------------------------------------------

  // m_Images contains handles to images owned by the swapchain.
  //
  // Once the swapchain is destroyed, these handles are no longer
  // valid. Clear the vector to prevent accidental reuse.
  m_Images.clear();

  // ----------------------------------------------------------
  // 3. RESET THE SWAPCHAIN STATE
  // ----------------------------------------------------------

  // The swapchain no longer exists.
  m_Swapchain = VK_NULL_HANDLE;

  // This is a non-owning logical device handle.
  // We no longer need to retain it after destroying the swapchain.
  m_Device = VK_NULL_HANDLE;

  // No swapchain image format is currently selected.
  m_ImageFormat = VK_FORMAT_UNDEFINED;

  m_Extent = {};

  // ----------------------------------------------------------
  // 4. PRESERVE SURFACE-SUPPORT INFORMATION
  // ----------------------------------------------------------

  // We intentionally retain:
  //
  // m_Capabilities
  // m_Formats
  // m_PresentModes
  // m_IsComplete
  //
  // These members describe the surface-support query, not the
  // lifetime of the swapchain itself.
  //
  // QuerySupport() is responsible for refreshing this information
  // when we prepare to create a replacement swapchain.
}

// Returns the Vulkan swapchain handle.
//
// Other renderer components will need this handle
// when acquiring and presenting swapchain images.
VkSwapchainKHR VulkanSwapchain::GetHandle() const { return m_Swapchain; }

VkFormat VulkanSwapchain::GetImageFormat() const { return m_ImageFormat; }

// Returns a read-only reference to the swapchain images.
//
// We return a reference instead of copying the vector,
// because these handles are managed by the swapchain.
const std::vector<VkImage> &VulkanSwapchain::GetImages() const {
  return m_Images;
}

bool VulkanSwapchain::QuerySupport(VkPhysicalDevice physicalDevice,
                                   VkSurfaceKHR surface) {
  m_IsComplete = false;

  m_Capabilities = {};
  m_Formats.clear();
  m_PresentModes.clear();

  if (physicalDevice == VK_NULL_HANDLE || surface == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Invalid physical device or surface.\n";
    return false;
  }

  // 1. Query Surface capabilities.
  VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
      physicalDevice, surface, &m_Capabilities);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to query surface capabilities. "
              << "VkResult: " << result << '\n';
    return false;
  }

  // 2. Query supported surface formats.
  uint32_t formatCount = 0;

  result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface,
                                                &formatCount, nullptr);

  if (result != VK_SUCCESS || formatCount == 0) {
    std::cerr << "[Aether] No surface formats available.\n";
    return false;
  }

  m_Formats.resize(formatCount);

  result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface,
                                                &formatCount, m_Formats.data());

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to retrieve surface formats. "
              << "VkResult: " << result << '\n';
    m_Formats.clear();
    return false;
  }

  m_Formats.resize(formatCount);

  // 3. Query supported presentation modes.
  uint32_t presentModeCount = 0;

  result = vkGetPhysicalDeviceSurfacePresentModesKHR(
      physicalDevice, surface, &presentModeCount, nullptr);

  if (result != VK_SUCCESS || presentModeCount == 0) {
    std::cerr << "[Aether] No presentation modes available.\n";
    m_Formats.clear();
    return false;
  }

  m_PresentModes.resize(presentModeCount);

  result = vkGetPhysicalDeviceSurfacePresentModesKHR(
      physicalDevice, surface, &presentModeCount, m_PresentModes.data());

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to retrieve presentation modes. "
              << "VkResult: " << result << '\n';
    m_PresentModes.clear();
    return false;
  }

  m_PresentModes.resize(presentModeCount);

  if (m_Formats.empty() || m_PresentModes.empty()) {
    std::cerr << "[Aether] Swapchain support is incomplete.\n";
    return false;
  }

  m_IsComplete = true;

  std::cout << "[Aether] Swapchain support queried successfully.\n";
  std::cout << "  Surface formats: " << m_Formats.size() << '\n';
  std::cout << "  Present modes:   " << m_PresentModes.size() << '\n';

  return true;
}

const VkSurfaceCapabilitiesKHR &VulkanSwapchain::GetCapabilities() const {
  return m_Capabilities;
}

const std::vector<VkSurfaceFormatKHR> &VulkanSwapchain::GetFormats() const {
  return m_Formats;
}

const std::vector<VkPresentModeKHR> &VulkanSwapchain::GetPresentModes() const {
  return m_PresentModes;
}

bool VulkanSwapchain::IsComplete() const { return m_IsComplete; }

VkSurfaceFormatKHR VulkanSwapchain::ChooseSurfaceFormat() const {

  // Prefer the standard 8-bit sRGB format for the initial renderer.
  for (const auto &format : m_Formats) {
    if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
        format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return format;
    }
  }

  // A surface may report VK_FORMAT_UNDEFINED to indicate that
  // the application is free to select an image format.
  if (m_Formats.size() == 1 &&
      m_Formats.front().format == VK_FORMAT_UNDEFINED) {

    return {VK_FORMAT_B8G8R8A8_SRGB, m_Formats.front().colorSpace};
  }

  // Otherwise, use the first format explicitly supported
  // by the surface.
  return m_Formats.front();
}

VkPresentModeKHR VulkanSwapchain::ChoosePresentMode() const {

  // Iterate through all presentation modes supported by the
  // physical device for the window surface.
  //
  // m_PresentModes was populated earlier by QuerySupport().
  for (const auto &mode : m_PresentModes) {

    // MAILBOX presentation mode:
    //
    // If the presentation queue is full, newer frames replace
    // older queued frames instead of waiting for them to display.
    //
    // This can reduce latency and avoid tearing, provided the
    // application can produce frames fast enough.
    //
    // It is not guaranteed to be supported, so we check first.
    if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
      return mode;
    }
  }

  // FIFO presentation mode:
  //
  // Frames are placed in a queue and displayed in order.
  // This behaves similarly to traditional vertical synchronization
  // (V-Sync), preventing tearing by synchronizing presentation
  // with the display's refresh cycle.
  //
  // VK_PRESENT_MODE_FIFO_KHR is guaranteed to be supported by
  // Vulkan for a surface that supports presentation.
  //
  // Therefore, it is our safe fallback when MAILBOX is unavailable.
  return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanSwapchain::ChooseExtent(uint32_t requestedWidth,
                                         uint32_t requestedHeight) const {

  // Vulkan surface capabilities describe the image dimensions
  // supported by the window system.
  //
  // Some window systems specify a fixed extent. In that case,
  // we MUST use the extent provided by Vulkan rather than
  // choosing our own dimensions.
  //
  // UINT32_MAX indicates that the extent is variable and we
  // are allowed to choose dimensions within the supported range.
  if (m_Capabilities.currentExtent.width != UINT32_MAX) {
    return m_Capabilities.currentExtent;
  }

  // The surface allows us to choose the extent, but our requested
  // window dimensions must remain within its supported limits.
  //
  // std::clamp(value, minimum, maximum):
  // - Returns minimum if value is too small.
  // - Returns maximum if value is too large.
  // - Otherwise, returns value unchanged.
  VkExtent2D actualExtent{};

  actualExtent.width =
      std::clamp(requestedWidth, m_Capabilities.minImageExtent.width,
                 m_Capabilities.maxImageExtent.width);

  actualExtent.height =
      std::clamp(requestedHeight, m_Capabilities.minImageExtent.height,
                 m_Capabilities.maxImageExtent.height);

  return actualExtent;
}

uint32_t VulkanSwapchain::ChooseImageCount() const {

  // Request one more image than the minimum required by the surface
  //
  // Having an additional image can give the GPU more flexibility:
  // if may render another frame while previously rendered frames
  // are waiting to be presented.
  uint32_t imageCount = m_Capabilities.minImageCount + 1;

  // A maxImageCount of 0 means the surface does not specify
  // an explicity upper limit.
  //
  // If a maximum is specified, make sure our requested image
  // count does not exceed it.
  if (m_Capabilities.maxImageCount > 0 &&
      imageCount > m_Capabilities.maxImageCount) {
    imageCount = m_Capabilities.maxImageCount;
  }

  return imageCount;
}

bool VulkanSwapchain::Create(VkPhysicalDevice physicalDevice, VkDevice device,
                             VkSurfaceKHR surface,
                             const VulkanQueueFamilies &queueFamilies,
                             uint32_t width, uint32_t height) {

  if (width == 0 || height == 0) {
    std::cerr << "[Aether] Cannot create swapchain with zero dimensions.\n";
    return false;
  }

  // ============================================================
  // 1. VALIDATE SWAPCHAIN CREATION REQUIREMENTS
  // ============================================================

  // Validate all required Vulkan handles and previously queried
  // surface information before accessing any cached data.
  //
  // QuerySupport() must have completed successfully before calling
  // Create(), because our selection helpers use its cached results.
  if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE ||
      surface == VK_NULL_HANDLE || !queueFamilies.IsComplete() ||
      !IsComplete()) {

    std::cerr << "[Aether] Invalid swapchain creation parameters "
                 "or missing surface support information.\n";

    return false;
  }

  // Prevent accidentally creating another swapchain over an
  // existing one, which could leak the previous Vulkan resource.
  if (m_Swapchain != VK_NULL_HANDLE) {
    std::cerr << "[Aether] Swapchain already exists.\n";
    return false;
  }

  // ============================================================
  // 2. SELECT SWAPCHAIN CONFIGURATION
  // ============================================================

  // Select the pixel format and color space supported by the surface.
  VkSurfaceFormatKHR surfaceFormat = ChooseSurfaceFormat();

  // Select the presentation strategy.
  // Prefer MAILBOX when available; otherwise, use FIFO.
  VkPresentModeKHR presentMode = ChoosePresentMode();

  // Determine the swapchain image dimensions.
  // The selected extent must respect the surface's limits.
  VkExtent2D extent = ChooseExtent(width, height);

  // Request one more image than the minimum, respecting the
  // surface's maximum image count if one is specified.
  uint32_t imageCount = ChooseImageCount();

  std::cout << "\n[Aether] Selected Swapchain Configuration:\n";

  std::cout << "  Requested extent: " << width << " x " << height << '\n';

  std::cout << "  Selected extent: " << extent.width << " x " << extent.height
            << '\n';

  std::cout << "  Surface current extent: "
            << m_Capabilities.currentExtent.width << " x "
            << m_Capabilities.currentExtent.height << '\n';

  std::cout << "  Minimum extent: " << m_Capabilities.minImageExtent.width
            << " x " << m_Capabilities.minImageExtent.height << '\n';

  std::cout << "  Maximum extent: " << m_Capabilities.maxImageExtent.width
            << " x " << m_Capabilities.maxImageExtent.height << '\n';

  std::cout << "  Image format: " << surfaceFormat.format << '\n';

  std::cout << "  Color space: " << surfaceFormat.colorSpace << '\n';

  std::cout << "  Present mode: " << presentMode << '\n';

  std::cout << "  Image count requested: " << imageCount << '\n';

  // ============================================================
  // 3. RETRIEVE QUEUE-FAMILY INDICES
  // ============================================================

  // Graphics queue family executes rendering commands.
  // Present queue family submits images to the window system.
  //
  // These may be the same family or two different families.
  uint32_t graphicsFamily = queueFamilies.GetGraphicsFamily().value();

  uint32_t presentFamily = queueFamilies.GetPresentFamily().value();

  // Store both indices because Vulkan needs them when using
  // concurrent image sharing.
  uint32_t queueFamilyIndices[] = {graphicsFamily, presentFamily};

  // ============================================================
  // 4. CONFIGURE IMAGE-SHARING MODE
  // ============================================================

  // EXCLUSIVE:
  // Used when graphics and presentation belong to the same
  // queue family. This avoids unnecessary ownership overhead.
  //
  // CONCURRENT:
  // Used when they belong to different queue families.
  // Both families can access swapchain images without explicit
  // queue-family ownership transfers.
  VkSharingMode sharingMode;

  if (graphicsFamily != presentFamily) {
    sharingMode = VK_SHARING_MODE_CONCURRENT;
  } else {
    sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  // ============================================================
  // 5. VALIDATE SURFACE IMAGE USAGE
  // ============================================================

  // Our initial renderer will render directly into swapchain images.
  // Therefore, the surface must support COLOR_ATTACHMENT usage.
  //
  // supportedUsageFlags is a bitmask describing the operations
  // supported by images belonging to this surface.
  if (!(m_Capabilities.supportedUsageFlags &
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) {

    std::cerr << "[Aether] Surface does not support "
                 "color attachment usage.\n";

    return false;
  }

  // ============================================================
  // 6. INITIALIZE SWAPCHAIN CREATION STRUCTURE
  // ============================================================

  // VkSwapchainCreateInfoKHR contains every configuration option
  // Vulkan needs to create our swapchain.
  //
  // Zero-initialization ensures that unspecified fields start
  // with zero values.
  VkSwapchainCreateInfoKHR createInfo{};

  // Identifies the type of Vulkan structure being provided.
  createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;

  // The window surface for which the swapchain will be created.
  createInfo.surface = surface;

  // Number of images requested for the swapchain.
  createInfo.minImageCount = imageCount;

  // Pixel format and color space.
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;

  // Resolution of every swapchain image.
  createInfo.imageExtent = extent;

  // We are rendering a regular 2D image, not an array of images.
  createInfo.imageArrayLayers = 1;

  // Swapchain images will be used as color attachments.
  createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  // Configure how graphics and presentation queues share images.
  createInfo.imageSharingMode = sharingMode;

  // Queue-family indices are only needed for concurrent sharing.
  if (sharingMode == VK_SHARING_MODE_CONCURRENT) {

    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = queueFamilyIndices;

  } else {

    // Exclusive sharing does not require queue-family indices.
    createInfo.queueFamilyIndexCount = 0;
    createInfo.pQueueFamilyIndices = nullptr;
  }

  // Use the surface's current orientation and transformation.
  createInfo.preTransform = m_Capabilities.currentTransform;

  // ============================================================
  // 7. SELECT COMPOSITE ALPHA MODE
  // ============================================================

  // Composite alpha controls how the swapchain image's alpha
  // channel is interpreted by the window system.
  //
  // We prefer OPAQUE because our initial engine does not require
  // transparent window composition.
  //
  // If OPAQUE is unavailable, try the other supported modes.
  const VkCompositeAlphaFlagBitsKHR compositeAlphaModes[] = {
      VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
      VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
      VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
      VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR};

  bool compositeAlphaFound = false;

  for (const auto &mode : compositeAlphaModes) {

    // supportedCompositeAlpha is a bitmask.
    // The bitwise AND checks whether this particular mode
    // is supported by the surface.
    if (m_Capabilities.supportedCompositeAlpha & mode) {

      createInfo.compositeAlpha = mode;
      compositeAlphaFound = true;

      break;
    }
  }

  // We must select a supported composite alpha mode.
  if (!compositeAlphaFound) {

    std::cerr << "[Aether] No supported composite alpha mode found.\n";

    return false;
  }

  // ============================================================
  // 8. CONFIGURE PRESENTATION
  // ============================================================

  // Use the presentation mode selected earlier.
  createInfo.presentMode = presentMode;

  // Allow Vulkan to discard pixels outside the visible region.
  createInfo.clipped = VK_TRUE;

  // This is the initial swapchain creation.
  // During swapchain recreation, this field can reference the
  // previous swapchain.
  createInfo.oldSwapchain = VK_NULL_HANDLE;

  // ============================================================
  // 9. CREATE THE ACTUAL VULKAN SWAPCHAIN
  // ============================================================

  // All configuration is now ready.
  //
  // vkCreateSwapchainKHR asks the Vulkan driver to allocate and
  // create the swapchain using the configuration above.
  //
  // On success, m_Swapchain receives a valid VkSwapchainKHR handle.
  VkResult result =
      vkCreateSwapchainKHR(device, &createInfo, nullptr, &m_Swapchain);

  // Always inspect the VkResult returned by Vulkan.
  if (result != VK_SUCCESS) {

    std::cerr << "[Aether] Failed to create Vulkan swapchain. "
              << "VkResult: " << result << '\n';

    m_Swapchain = VK_NULL_HANDLE;

    return false;
  }

  // Store the logical device used to create this swapchain.
  //
  // The destructor needs this handle because
  // vkDestroySwapchainKHR requires the same logical device.
  //
  // This is a non-owning handle. VulkanDevice remains responsible
  // for destroying the logical device itself.
  m_Device = device;

  m_ImageFormat = surfaceFormat.format;

  // Store the actual swapchain dimensions.
  // Other renderer components use this extent when recording
  // rendering commands and configuring viewport dimensions.
  m_Extent = extent;
  // ============================================================
  // 10. RETRIEVE SWAPCHAIN IMAGE COUNT
  // ============================================================

  // A swapchain manages multiple VkImage objects.
  //
  // We first query how many images Vulkan actually created.
  // We cannot assume this is exactly the number we requested,
  // because the implementation determines the final image count.

  uint32_t actualImageCount = 0;

  result = vkGetSwapchainImagesKHR(m_Device, m_Swapchain, &actualImageCount,
                                   nullptr);

  // Check whether Vulkan successfully returned the image count.
  if (result != VK_SUCCESS || actualImageCount == 0) {
    std::cerr << "[Aether] Failed to retrieve swapchain image count. "
              << "VkResult: " << result << '\n';

    Destroy();

    return false;
  }

  // ============================================================
  // 11. RETRIEVE SWAPCHAIN IMAGES
  // ============================================================

  // Allocate enough space to store every image handle.
  //
  // We use the actual count returned by Vulkan rather than
  // the number we originally requested.
  m_Images.resize(actualImageCount);

  // Retrive the actual VkImage handles.
  //
  // m_Images.data() gives Vulkan access to the vector's
  // underlying memory so it can write the image handles into it.
  result = vkGetSwapchainImagesKHR(m_Device, m_Swapchain, &actualImageCount,
                                   m_Images.data());

  // VK_INCOMPLETE means Vulkan could not return all images
  // into the provided array. Treat that as a failure for now.
  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to retrive swapchain images. "
              << "VkResult: " << result << '\n';

    Destroy();

    return false;
  }

  // Confirm how many images Vulkan provided.
  std::cout << "[Aether] Retrived " << m_Images.size()
            << " swapchain images.\n";

  std::cout << "[Aether] Vulkan swapchain created successfully.\n";

  // All swapchain creation operations completed successfully.
  return true;
}

VkExtent2D VulkanSwapchain::GetExtent() const { return m_Extent; }

} // namespace Aether
