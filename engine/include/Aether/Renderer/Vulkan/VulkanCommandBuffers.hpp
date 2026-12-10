
#pragma once

#include <vulkan/vulkan.h>

#include <vector>

namespace Aether {

class VulkanCommandBuffers {
public:
  // Starts with no command buffers allocated.
  VulkanCommandBuffers() = default;

  // Releases command buffers allocated from the command pool.
  // The command pool must still be alive when this destructor runs.
  ~VulkanCommandBuffers();

  // Command buffers are owned by their command pool.
  // Copying their handles would create ownership problems.
  VulkanCommandBuffers(const VulkanCommandBuffers &) = delete;
  VulkanCommandBuffers &operator=(const VulkanCommandBuffers &) = delete;

  // Allocates primary command buffers from the supplied command pool.
  //
  // device:
  //   Logical device used for allocation.
  //
  // commandPool:
  //   Pool from which the command buffers will be allocated.
  //
  // count:
  //   Number of command buffers to allocate.
  bool Initialize(VkDevice device, VkCommandPool commandPool, uint32_t count);

  // Releases all allocated command buffers.
  // The command pool must remain alive during this operation.
  void Destroy();

  // Resets a command buffer so it can be recorded again.
  // The command buffer must not be pending execution on the GPU.
  bool Reset(uint32_t bufferIndex);

  // Begins recording commands into the selected command buffer.
  //
  // bufferIndex:
  //   Index of the command buffer in m_Buffers.
  //
  // flags:
  //   Controls how the command buffer will be used.
  //   ONE_TIME_SUBMIT indicates that it will be submitted only once.
  bool BeginRecording(uint32_t bufferIndex,
                      VkCommandBufferUsageFlags flags =
                          VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

  // Ends recording and makes the command buffer ready for submission.
  bool EndRecording(uint32_t bufferIndex);

  // Records an image memory barrier that transitions an image
  // from one layout to another.
  //
  // The source and destination stages describe when the transition
  // must occur relative to other GPU operations.
  //
  // The access masks describe how those operations access the image.
  bool TransitionImageLayout(uint32_t bufferIndex, VkImage image,
                             VkImageLayout oldLayout, VkImageLayout newLayout,
                             VkPipelineStageFlags sourceStage,
                             VkPipelineStageFlags destinationStage,
                             VkAccessFlags sourceAccess,
                             VkAccessFlags destinationAccess,
                             VkImageAspectFlags aspectMask);

  // Provides read-only access to the allocated command buffers.
  const std::vector<VkCommandBuffer> &GetBuffers() const;

  // Indicates whether allocation completed successfully.
  bool IsComplete() const;

private:
  // The command pool owns these command buffers.
  VkCommandPool m_CommandPool = VK_NULL_HANDLE;

  // Retained for operations that require the logical device.
  VkDevice m_Device = VK_NULL_HANDLE;

  std::vector<VkCommandBuffer> m_Buffers;

  bool m_IsComplete = false;
};

} // namespace Aether
