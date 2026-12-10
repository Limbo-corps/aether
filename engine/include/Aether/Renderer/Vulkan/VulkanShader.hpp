#pragma once

#include <vulkan/vulkan.h>

#include <string>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanShader {
public:
  VulkanShader() = default;
  ~VulkanShader();

  // Prevent copying Vulkan shader ownership
  VulkanShader(const VulkanShader &) = delete;
  VulkanShader &operator=(const VulkanShader &) = delete;

  // Load SPIR-V bytecode and create a Vulkan shader module.
  bool Load(VkDevice device, const std::string &filepath);

  // Release the Vulkan shader module
  void Destroy();

  VkShaderModule GetHandle() const { return m_ShaderModule; }

private:
  VkDevice m_Device = VK_NULL_HANDLE;
  VkShaderModule m_ShaderModule = VK_NULL_HANDLE;

  std::vector<char> m_Bytecode;
};

} // namespace Aether
