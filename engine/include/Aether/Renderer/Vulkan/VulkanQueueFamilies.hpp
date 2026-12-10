#pragma once

#include <cstdint>
#include <optional>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanQueueFamilies {
public:
  bool Find(VkPhysicalDevice device, VkSurfaceKHR surface);

  bool IsComplete() const;

  std::optional<uint32_t> GetGraphicsFamily() const;
  std::optional<uint32_t> GetComputeFamily() const;
  std::optional<uint32_t> GetTransferFamily() const;
  std::optional<uint32_t> GetPresentFamily() const;

private:
  std::optional<uint32_t> m_GraphicsFamily;
  std::optional<uint32_t> m_ComputeFamily;
  std::optional<uint32_t> m_TransferFamily;
  std::optional<uint32_t> m_PresentFamily;
};

} // namespace Aether
