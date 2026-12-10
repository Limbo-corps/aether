#pragma once

#include <vulkan/vulkan.h>

#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanImageViews {
public:
  // Creates an empty image view manager
  // Actual Vulkan image views are created later through Initialize().
  VulkanImageViews() = default;

  // Releases all image views owned by this class.
  // The logical device must still be alive when this destructor runs.
  ~VulkanImageViews();

  // Image views are Vulkan resources. Copying this class would duplicate
  // their handles and could cause the same views to be destroyed twice.
  VulkanImageViews(const VulkanImageViews &) = delete;
  VulkanImageViews &operator=(const VulkanImageViews &) = delete;

  // Creates one VkImageView for every image supplied by the swapchain
  //
  // device:
  //  The logical device used to create image views.
  //
  // images:
  //  The VkImage handles retrived from the swapchain.
  //
  // imageFormat:
  //  The format selected when the swapchain was created.
  bool Initialize(VkDevice device, const std::vector<VkImage> &images,
                  VkFormat imageFormat);

  // Provides read-only access to the created image-views handles.
  // Other renderer components will need these handles when setting up
  // rendering attachments.
  const std::vector<VkImageView> &GetViews() const;

  // Reports whether the image-view Initialization completed successfully.
  bool IsComplete() const;

  // Destroys all image views currently owned by this object.
  // Can be called explicitly during swapchain recreation.
  void Destroy();

private:
  // The device is not owned by this class.
  // We retain it's handle because vkDestroyImageView requires it.
  VkDevice m_Device = VK_NULL_HANDLE;

  // These are the iamge views created and owned by this class.
  std::vector<VkImageView> m_Views;

  // Tracks whether every requested image view was created successfully.
  bool m_IsComplete = false;
};

} // namespace Aether
