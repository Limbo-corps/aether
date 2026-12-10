
#include <Aether/Renderer/Vulkan/VulkanSyncObjects.hpp>

#include <iostream>

namespace Aether {

// The destructor releases all Vulkan synchronization objects owned
// by this class.
//
// Destroy() is also used during initialization failure, allowing us
// to centralize resource cleanup.
VulkanSyncObjects::~VulkanSyncObjects() { Destroy(); }

void VulkanSyncObjects::Destroy() {

  // Every Vulkan synchronization object belongs to a logical device.
  // Without a valid device, there are no objects we can destroy.
  if (m_Device == VK_NULL_HANDLE) {
    return;
  }

  // Destroy all fences created for the frame slots.
  //
  // Fences track completion of GPU queue submissions and allow the
  // CPU to determine when previously submitted work has finished.
  for (VkFence fence : m_InFlightFences) {
    if (fence != VK_NULL_HANDLE) {
      vkDestroyFence(m_Device, fence, nullptr);
    }
  }

  // Destroy render-finished semaphores.
  //
  // These semaphores are associated with swapchain images.
  // Presentation operations wait on them before displaying images.
  for (VkSemaphore semaphore : m_RenderFinishedSemaphores) {
    if (semaphore != VK_NULL_HANDLE) {
      vkDestroySemaphore(m_Device, semaphore, nullptr);
    }
  }

  // Destroy image-available semaphores.
  //
  // These semaphores are associated with frame slots and are signaled
  // when swapchain image acquisition completes.
  for (VkSemaphore semaphore : m_ImageAvailableSemaphores) {
    if (semaphore != VK_NULL_HANDLE) {
      vkDestroySemaphore(m_Device, semaphore, nullptr);
    }
  }

  // Clear the vectors after destroying their Vulkan objects.
  //
  // This also handles partial initialization: null handles are ignored,
  // while successfully created objects are released.
  m_InFlightFences.clear();
  m_RenderFinishedSemaphores.clear();
  m_ImageAvailableSemaphores.clear();

  // Reset the manager to its uninitialized state.
  m_Device = VK_NULL_HANDLE;
  m_FramesInFlight = 0;
  m_SwapchainImageCount = 0;
  m_IsComplete = false;
}

bool VulkanSyncObjects::Initialize(VkDevice device, uint32_t framesInFlight,
                                   uint32_t swapchainImageCount) {

  // Validate the initialization parameters.
  //
  // A valid logical device is required to create Vulkan objects.
  // Both frame slots and swapchain images must have nonzero counts.
  // Reinitializing an already initialized manager is not supported.
  if (device == VK_NULL_HANDLE || framesInFlight == 0 ||
      swapchainImageCount == 0 || m_IsComplete) {

    std::cerr << "[Aether] Invalid synchronization object "
                 "initialization parameters.\n";
    return false;
  }

  // Store the logical device.
  // All synchronization objects created by this manager belong to it.
  m_Device = device;

  // Store the number of frame slots and swapchain images.
  m_FramesInFlight = framesInFlight;
  m_SwapchainImageCount = swapchainImageCount;

  // Allocate storage for frame-indexed synchronization objects.
  //
  // Initially, every handle is VK_NULL_HANDLE.
  // This allows Destroy() to safely clean up partially initialized
  // resources if a Vulkan creation operation fails.
  m_ImageAvailableSemaphores.resize(framesInFlight, VK_NULL_HANDLE);

  m_InFlightFences.resize(framesInFlight, VK_NULL_HANDLE);

  // Allocate storage for image-indexed render-finished semaphores.
  //
  // The number of these semaphores must match the number of
  // swapchain images, not the number of frames in flight.
  m_RenderFinishedSemaphores.resize(swapchainImageCount, VK_NULL_HANDLE);

  // Semaphore creation information.
  //
  // Semaphores are initially unsignaled.
  // We do not need any additional creation flags here.
  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  // Fence creation information.
  //
  // Fences are created in the signaled state.
  //
  // Why?
  // Before the application submits its first GPU command, there is
  // no previous submission that could signal the fence.
  //
  // If the fence started unsignaled, the first WaitForFrame() call
  // would block indefinitely.
  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  // ------------------------------------------------------------
  // STEP 1: Create frame-indexed synchronization objects.
  // ------------------------------------------------------------
  //
  // Each frame slot gets:
  // - One image-available semaphore.
  // - One in-flight fence.
  //
  // These objects are reused when the application cycles back
  // to the corresponding frame slot.
  for (uint32_t i = 0; i < framesInFlight; ++i) {

    // Create the image-available semaphore.
    //
    // Later, vkAcquireNextImageKHR() will signal this semaphore
    // when a swapchain image becomes available.
    //
    // The graphics queue will wait on it before rendering to
    // the acquired image.
    if (vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr,
                          &m_ImageAvailableSemaphores[i]) != VK_SUCCESS) {

      std::cerr << "[Aether] Failed to create image-available "
                   "semaphore.\n";

      // Release every object successfully created so far.
      Destroy();
      return false;
    }

    // Create an initially signaled fence for this frame slot.
    //
    // The CPU will wait on this fence before reusing resources
    // associated with the frame.
    //
    // A future vkQueueSubmit() operation will associate this fence
    // with GPU work and signal it when that work completes.
    if (vkCreateFence(m_Device, &fenceInfo, nullptr, &m_InFlightFences[i]) !=
        VK_SUCCESS) {

      std::cerr << "[Aether] Failed to create in-flight fence.\n";

      Destroy();
      return false;
    }
  }

  // ------------------------------------------------------------
  // STEP 2: Create swapchain-image-indexed synchronization objects.
  // ------------------------------------------------------------
  //
  // Each swapchain image gets one render-finished semaphore.
  //
  // When rendering to swapchain image i:
  // - The graphics submission signals semaphore i.
  // - The presentation operation waits on semaphore i.
  //
  // This separates presentation synchronization from the CPU's
  // frame-slot indexing.
  for (uint32_t i = 0; i < swapchainImageCount; ++i) {

    if (vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr,
                          &m_RenderFinishedSemaphores[i]) != VK_SUCCESS) {

      std::cerr << "[Aether] Failed to create render-finished "
                   "semaphore.\n";

      Destroy();
      return false;
    }
  }

  // Initialization is complete only after every synchronization
  // object has been created successfully.
  m_IsComplete = true;

  std::cout << "[Aether] Created synchronization objects.\n";
  std::cout << "[Aether] Frames in flight: " << m_FramesInFlight << '\n';
  std::cout << "[Aether] Swapchain images: " << m_SwapchainImageCount << '\n';

  return true;
}

bool VulkanSyncObjects::WaitForFrame(uint32_t frameIndex) {

  // Validate initialization and the requested frame index.
  if (!m_IsComplete || frameIndex >= m_FramesInFlight) {
    std::cerr << "[Aether] Invalid frame index or synchronization "
                 "objects not initialized.\n";
    return false;
  }

  // Wait until the GPU finishes the previous submission associated
  // with this frame slot.
  //
  // vkWaitForFences() blocks the CPU thread until the fence is signaled.
  //
  // Parameters:
  // m_Device                  - Logical device owning the fence.
  // 1                         - Number of fences to wait for.
  // &m_InFlightFences[index]  - Fence associated with this frame.
  // VK_TRUE                   - Wait for all supplied fences.
  // UINT64_MAX                - Wait indefinitely.
  VkResult result = vkWaitForFences(m_Device, 1, &m_InFlightFences[frameIndex],
                                    VK_TRUE, UINT64_MAX);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to wait for frame fence. Error: " << result
              << '\n';
    return false;
  }

  return true;
}

bool VulkanSyncObjects::ResetFrameFence(uint32_t frameIndex) {

  // Validate initialization and the requested frame index.
  if (!m_IsComplete || frameIndex >= m_FramesInFlight) {
    std::cerr << "[Aether] Invalid frame index or synchronization "
                 "objects not initialized.\n";
    return false;
  }

  // Reset the fence from signaled to unsignaled.
  //
  // A subsequent GPU queue submission must use this fence.
  // The GPU will signal it again when the associated work completes.
  //
  // IMPORTANT:
  // Reset the fence immediately before the submission that will
  // signal it. Do not reset it prematurely.
  //
  // For example, if image acquisition fails after resetting the fence,
  // there may be no submission to signal it, causing a future wait
  // to block indefinitely.
  VkResult result = vkResetFences(m_Device, 1, &m_InFlightFences[frameIndex]);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to reset frame fence. Error: " << result
              << '\n';
    return false;
  }

  return true;
}

VkSemaphore
VulkanSyncObjects::GetImageAvailableSemaphore(uint32_t frameIndex) const {

  // Image-available semaphores are indexed by frame slot.
  if (!m_IsComplete || frameIndex >= m_FramesInFlight) {
    return VK_NULL_HANDLE;
  }

  return m_ImageAvailableSemaphores[frameIndex];
}

VkSemaphore
VulkanSyncObjects::GetRenderFinishedSemaphore(uint32_t imageIndex) const {

  // Render-finished semaphores are indexed by swapchain image.
  //
  // Do not validate this index against m_FramesInFlight.
  // The number of swapchain images can differ from the number of
  // concurrently processed frames.
  if (!m_IsComplete || imageIndex >= m_SwapchainImageCount) {
    return VK_NULL_HANDLE;
  }

  return m_RenderFinishedSemaphores[imageIndex];
}

VkFence VulkanSyncObjects::GetInFlightFence(uint32_t frameIndex) const {

  // In-flight fences are indexed by frame slot.
  if (!m_IsComplete || frameIndex >= m_FramesInFlight) {
    return VK_NULL_HANDLE;
  }

  return m_InFlightFences[frameIndex];
}

uint32_t VulkanSyncObjects::GetFramesInFlight() const {
  return m_FramesInFlight;
}

uint32_t VulkanSyncObjects::GetSwapchainImageCount() const {
  return m_SwapchainImageCount;
}

bool VulkanSyncObjects::IsComplete() const { return m_IsComplete; }

} // namespace Aether
