
#pragma once

// Provides queue-family information required when configuring
// how graphics and presentation queues share swapchain images.
#include <Aether/Renderer/Vulkan/VulkanQueueFamilies.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Aether {

class VulkanSwapchain {
public:
  // ------------------------------------------------------------
  // CONSTRUCTION AND DESTRUCTION
  // ------------------------------------------------------------

  VulkanSwapchain() = default;

  // Destroys the swapchain using the logical device that created it.
  ~VulkanSwapchain();

  // A swapchain owns a Vulkan resource and should not be copied.
  // Copying its handle would result in multiple objects attempting
  // to destroy the same Vulkan resource.
  VulkanSwapchain(const VulkanSwapchain &) = delete;
  VulkanSwapchain &operator=(const VulkanSwapchain &) = delete;

  // ------------------------------------------------------------
  // INITIALIZATION
  // ------------------------------------------------------------

  // Queries the surface capabilities, supported image formats,
  // and presentation modes of the selected physical device.
  //
  // This information is cached and used later by Create().
  bool QuerySupport(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface);

  // Creates the actual Vulkan swapchain.
  //
  // Requires:
  // - A valid physical device and logical device.
  // - A valid window surface.
  // - Complete graphics and presentation queue-family information.
  // - Successful surface-support discovery through QuerySupport().
  //
  // Width and height represent the requested swapchain dimensions.
  bool Create(VkPhysicalDevice physicalDevice, VkDevice device,
              VkSurfaceKHR surface, const VulkanQueueFamilies &queueFamilies,
              uint32_t width, uint32_t height);

  // ------------------------------------------------------------
  // RESOURCE CLEANUP
  // ------------------------------------------------------------

  // Explicitly destroys the current Vulkan swapchain.
  //
  // Normally, the destructor handles cleanup when the object
  // goes out of scope. However, swapchain recreation happens
  // while the application is still running.
  //
  // This method allows us to destroy the old swapchain and
  // reuse this object to create a replacement.
  void Destroy();

  // ------------------------------------------------------------
  // ACCESSORS
  // ------------------------------------------------------------

  // Returns the Vulkan swapchain handle.
  VkSwapchainKHR GetHandle() const;

  // Returns the images managed by this swapchain.
  //
  // These images are owned by Vulkan's swapchain.
  // The caller must not destroy them individually.
  //
  // A const reference avoids copying the vector.
  const std::vector<VkImage> &GetImages() const;

  // Returns the surface capabilities discovered by QuerySupport().
  const VkSurfaceCapabilitiesKHR &GetCapabilities() const;

  // Returns the supported surface image formats.
  const std::vector<VkSurfaceFormatKHR> &GetFormats() const;

  // Returns the actual dimensions selected for the swapchain images.
  //
  // These dimensions are selected by ChooseExtent() and passed
  // to vkCreateSwapchainKHR().
  //
  // The renderer uses this extent to configure its rendering area.
  VkExtent2D GetExtent() const;

  // Returns the supported presentation modes.
  const std::vector<VkPresentModeKHR> &GetPresentModes() const;

  // Returns the pixel format selected when the swapchain was created.
  // Image views must use the same format as their underlying swapchain images.
  VkFormat GetImageFormat() const;

  // Indicates whether surface-support discovery succeeded.
  bool IsComplete() const;

private:
  // ------------------------------------------------------------
  // CONFIGURATION HELPERS
  // ------------------------------------------------------------

  // Selects the preferred image format and color space.
  VkSurfaceFormatKHR ChooseSurfaceFormat() const;

  // Selects the presentation strategy.
  // Prefers MAILBOX and falls back to FIFO.
  VkPresentModeKHR ChoosePresentMode() const;

  // Determines the dimensions of the swapchain images.
  //
  // Uses the fixed extent provided by the window system when
  // available. Otherwise, clamps the requested dimensions
  // to the supported minimum and maximum extents.
  VkExtent2D ChooseExtent(uint32_t requestedWidth,
                          uint32_t requestedHeight) const;

  // Determines how many images the swapchain should contain.
  //
  // Requests one more than the minimum image count, while
  // respecting the maximum count when the surface specifies one.
  uint32_t ChooseImageCount() const;

private:
  // ------------------------------------------------------------
  // VULKAN RESOURCE HANDLES
  // ------------------------------------------------------------

  // Non-owning handle to the logical device used to create
  // and destroy this swapchain.
  //
  // The VulkanDevice object remains responsible for destroying
  // the logical device itself.
  VkDevice m_Device = VK_NULL_HANDLE;

  // The actual Vulkan swapchain resource.
  VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;

  // Pixel format selected for the swapchain images.
  // VK_FORMAT_UNDEFINED means that no swapchain format has been selected yet.
  VkFormat m_ImageFormat = VK_FORMAT_UNDEFINED;

  // ------------------------------------------------------------
  // SWAPCHAIN DATA
  // ------------------------------------------------------------

  // Images created and managed by the swapchain.
  //
  // We store their handles so the renderer can access them
  // when acquiring and rendering frames.
  std::vector<VkImage> m_Images;

  // Actual width and height selected when the swapchain was created.
  //
  // This is the result of ChooseExtent(), not necessarily the
  // dimensions originally requested by the application.
  VkExtent2D m_Extent{};

  // ------------------------------------------------------------
  // CACHED SURFACE SUPPORT INFORMATION
  // ------------------------------------------------------------

  // Describes the capabilities and limitations of the window surface.
  VkSurfaceCapabilitiesKHR m_Capabilities{};

  // Supported image formats and color spaces.
  std::vector<VkSurfaceFormatKHR> m_Formats;

  // Supported presentation modes.
  std::vector<VkPresentModeKHR> m_PresentModes;

  // Becomes true after QuerySupport() successfully retrieves
  // all required surface information.
  bool m_IsComplete = false;
};

} // namespace Aether
