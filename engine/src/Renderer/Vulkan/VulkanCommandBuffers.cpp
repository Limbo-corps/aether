
#include <Aether/Renderer/Vulkan/VulkanCommandBuffers.hpp>

#include <cstdint>
#include <iostream>
#include <sys/types.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

// ============================================================
// DESTRUCTOR AND RESOURCE CLEANUP
// ============================================================

VulkanCommandBuffers::~VulkanCommandBuffers() {
  // Ensure allocated command buffers are released when this
  // manager is destroyed.
  Destroy();
}

void VulkanCommandBuffers::Destroy() {

  // Command buffers are allocated from a command pool.
  // We must free them while both the logical device and
  // their originating command pool are still valid.
  //
  // The GPU must also have finished executing these buffers
  // before they are freed. Application handles that using
  // VulkanDevice::WaitIdle() during swapchain recreation.
  if (m_Device != VK_NULL_HANDLE && m_CommandPool != VK_NULL_HANDLE &&
      !m_Buffers.empty()) {

    vkFreeCommandBuffers(m_Device, m_CommandPool,
                         static_cast<uint32_t>(m_Buffers.size()),
                         m_Buffers.data());
  }

  // Clear the stored handles and reset the manager.
  // This allows Initialize() to allocate a new set of
  // command buffers later.
  m_Buffers.clear();
  m_Device = VK_NULL_HANDLE;
  m_CommandPool = VK_NULL_HANDLE;
  m_IsComplete = false;
}

// ============================================================
// COMMAND BUFFER ALLOCATION
// ============================================================

bool VulkanCommandBuffers::Initialize(VkDevice device,
                                      VkCommandPool commandPool,
                                      uint32_t count) {

  // Both handles must be valid before allocating command buffers.
  if (device == VK_NULL_HANDLE || commandPool == VK_NULL_HANDLE) {
    std::cerr << "[Aether] Invalid device or command pool.\n";
    return false;
  }

  // A zero-sized allocation is not useful.
  if (count == 0) {
    std::cerr << "[Aether] Command buffer count cannot be zero.\n";
    return false;
  }

  // Prevent accidental reinitialization.
  // Destroy() must be called before allocating another set.
  if (!m_Buffers.empty() || m_IsComplete) {
    std::cerr << "[Aether] Command buffers already allocated.\n";
    return false;
  }

  // Retain the handles for the lifetime of this manager.
  m_Device = device;
  m_CommandPool = commandPool;

  // Describe the command buffers we want Vulkan to allocate.
  VkCommandBufferAllocateInfo allocationInfo{};
  allocationInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocationInfo.commandPool = m_CommandPool;

  // Primary command buffers can be submitted directly to a queue.
  allocationInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

  // Allocate the requested number of command buffers.
  allocationInfo.commandBufferCount = count;

  // Prepare storage for the returned Vulkan handles.
  m_Buffers.resize(count);

  // Ask Vulkan to allocate the command buffers from our pool.
  VkResult result =
      vkAllocateCommandBuffers(m_Device, &allocationInfo, m_Buffers.data());

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to allocate Vulkan command buffers. "
              << "Error: " << result << '\n';

    // Allocation failed, so reset the manager's state.
    m_Buffers.clear();
    m_Device = VK_NULL_HANDLE;
    m_CommandPool = VK_NULL_HANDLE;

    return false;
  }

  m_IsComplete = true;

  std::cout << "[Aether] Allocated " << m_Buffers.size()
            << " Vulkan command buffer(s) successfully.\n";

  return true;
}

bool VulkanCommandBuffers::Reset(uint32_t bufferIndex) {

  // Ensure command-buffer allocation was successful.
  if (!m_IsComplete) {
    std::cerr << "[Aether] Command buffers are not initialized.\n";
    return false;
  }

  // Prevent accessing an Invalid command-buffer index
  if (bufferIndex >= m_Buffers.size()) {
    std::cerr << "[Aether] Invalid command buffer index.\n";
    return false;
  }

  // Reset the command buffer to its initial state.
  // This discards its previously recorded commands.
  VkResult result = vkResetCommandBuffer(m_Buffers[bufferIndex], 0);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to reset command buffer. "
              << "VkResult: " << result << '\n';
    return false;
  }

  return true;
}

// ============================================================
// COMMAND BUFFER RECORDING
// ============================================================

bool VulkanCommandBuffers::BeginRecording(uint32_t bufferIndex,
                                          VkCommandBufferUsageFlags flags) {

  // Ensure the command buffers were allocated successfully.
  if (!m_IsComplete) {
    std::cerr << "[Aether] Command buffers are not initialized.\n";
    return false;
  }

  // Validate the requested index before accessing the vector.
  if (bufferIndex >= m_Buffers.size()) {
    std::cerr << "[Aether] Invalid command buffer index.\n";
    return false;
  }

  // Describe how recording should begin.
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = flags;

  // Begin recording GPU commands into the selected command buffer.
  VkResult result = vkBeginCommandBuffer(m_Buffers[bufferIndex], &beginInfo);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to begin command buffer recording. "
              << "Error: " << result << '\n';
    return false;
  }

  return true;
}

bool VulkanCommandBuffers::EndRecording(uint32_t bufferIndex) {

  // Ensure command buffers were allocated successfully.
  if (!m_IsComplete) {
    std::cerr << "[Aether] Command buffers are not initialized.\n";
    return false;
  }

  // Validate the requested index.
  if (bufferIndex >= m_Buffers.size()) {
    std::cerr << "[Aether] Invalid command buffer index.\n";
    return false;
  }

  // Finish recording and transition the command buffer
  // into the executable state.
  VkResult result = vkEndCommandBuffer(m_Buffers[bufferIndex]);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to end command buffer recording. "
              << "Error: " << result << '\n';
    return false;
  }

  return true;
}

// ============================================================
// IMAGE LAYOUT TRANSITIONS
// ============================================================

bool VulkanCommandBuffers::TransitionImageLayout(
    uint32_t bufferIndex, VkImage image, VkImageLayout oldLayout,
    VkImageLayout newLayout, VkPipelineStageFlags sourceStage,
    VkPipelineStageFlags destinationStage, VkAccessFlags sourceAccess,
    VkAccessFlags destinationAccess, VkImageAspectFlags aspectMask) {
  // Validate the command buffer, image, and aspect mask.
  if (!m_IsComplete || bufferIndex >= m_Buffers.size() ||
      image == VK_NULL_HANDLE || aspectMask == 0) {
    return false;
  }

  // Describe the memory dependency between image operations.
  VkImageMemoryBarrier barrier{};

  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  barrier.srcAccessMask = sourceAccess;
  barrier.dstAccessMask = destinationAccess;

  barrier.oldLayout = oldLayout;
  barrier.newLayout = newLayout;

  // No queue-family ownership transfer is required.
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

  barrier.image = image;

  // Specify which image aspect this barrier applies to.
  barrier.subresourceRange.aspectMask = aspectMask;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;

  // Record the image memory barrier.
  vkCmdPipelineBarrier(m_Buffers[bufferIndex], sourceStage, destinationStage, 0,
                       0, nullptr, 0, nullptr, 1, &barrier);

  return true;
}

// ============================================================
// ACCESSORS
// ============================================================

const std::vector<VkCommandBuffer> &VulkanCommandBuffers::GetBuffers() const {
  return m_Buffers;
}

bool VulkanCommandBuffers::IsComplete() const { return m_IsComplete; }

} // namespace Aether
