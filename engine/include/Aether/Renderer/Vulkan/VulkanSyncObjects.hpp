
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Aether {

class VulkanSyncObjects {
public:
  VulkanSyncObjects() = default;

  ~VulkanSyncObjects();

  // Vulkan handles are owned by this class.
  // Copying would result in multiple objects attempting to destroy
  // the same Vulkan resources.
  VulkanSyncObjects(const VulkanSyncObjects &) = delete;
  VulkanSyncObjects &operator=(const VulkanSyncObjects &) = delete;

  // Creates synchronization objects for the requested number of
  // frames in flight and swapchain images.
  //
  // Frame-indexed objects:
  // - Image-available semaphores
  // - In-flight fences
  //
  // Image-indexed objects:
  // - Render-finished semaphores
  bool Initialize(VkDevice device, uint32_t framesInFlight,
                  uint32_t swapchainImageCount);

  // Wait until the GPU has finished processing the specified frame.
  bool WaitForFrame(uint32_t frameIndex);

  // Reset the frame fence before submitting new GPU work.
  bool ResetFrameFence(uint32_t frameIndex);

  // Returns the semaphore associated with a frame slot.
  VkSemaphore GetImageAvailableSemaphore(uint32_t frameIndex) const;

  // Returns the semaphore associated with a swapchain image.
  VkSemaphore GetRenderFinishedSemaphore(uint32_t imageIndex) const;

  // Returns the fence associated with a frame slot.
  VkFence GetInFlightFence(uint32_t frameIndex) const;

  // Releases all synchronization objects currently owned by this class.
  // Resets the manager so initialization can be retried.
  void Destroy();

  uint32_t GetFramesInFlight() const;

  uint32_t GetSwapchainImageCount() const;

  bool IsComplete() const;

private:
  // Logical device used to create and destroy synchronization objects.
  VkDevice m_Device = VK_NULL_HANDLE;

  // Frame-indexed synchronization objects.
  std::vector<VkSemaphore> m_ImageAvailableSemaphores;
  std::vector<VkFence> m_InFlightFences;

  // Swapchain-image-indexed synchronization objects.
  std::vector<VkSemaphore> m_RenderFinishedSemaphores;

  // Number of concurrently processed frame slots.
  uint32_t m_FramesInFlight = 0;

  // Number of images belonging to the swapchain.
  uint32_t m_SwapchainImageCount = 0;

  // Indicates whether initialization completed successfully.
  bool m_IsComplete = false;
};

} // namespace Aether
