#include <Aether/Renderer/Vulkan/VulkanShader.hpp>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <ios>
#include <iostream>
#include <pthread.h>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanShader::~VulkanShader() { Destroy(); }

bool VulkanShader::Load(VkDevice device, const std::string &filepath) {
  // A valid Vulkan logical device is required to create a shader module.
  if (device == VK_NULL_HANDLE) {
    std::cerr << "[VulkanShader] Invalid Vulkan device.\n";
    return false;
  }

  // Release any previously loaded shader module.
  Destroy();

  // Open the compiled SPIR-V file in binary mode.
  std::ifstream file(filepath, std::ios::ate | std::ios::binary);

  if (!file.is_open()) {
    std::cerr << "[VulkanShader] Failed to open: " << filepath << '\n';
    return false;
  }

  // Since we opened the file with ios::ate, tellg() gives its size.
  const std::streamsize fileSize = file.tellg();

  // SPIR-V instructions are stored as 32-bit words.
  if (fileSize <= 0 || fileSize % sizeof(uint32_t) != 0) {
    std::cerr << "[VulkanShader] Invalid SPIR-V file size: " << filepath
              << '\n';
    return false;
  }

  // Allocate the memory and read the complete SPIR-V bytecode.
  m_Bytecode.resize(static_cast<size_t>(fileSize));

  file.seekg(0);
  file.read(m_Bytecode.data(), fileSize);
  file.close();

  if (!file) {
    std::cerr << "[VulkanShader] Failed to read: " << filepath << '\n';
    m_Bytecode.clear();
    return false;
  }

  // Vulkan expects pCode to point to aligned 32-bit words.
  std::vector<uint32_t> alignedCode(m_Bytecode.size() / sizeof(uint32_t));

  std::memcpy(alignedCode.data(), m_Bytecode.data(), m_Bytecode.size());

  // Describe the shader bytecode to Vulkan.
  VkShaderModuleCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  createInfo.codeSize = m_Bytecode.size();
  createInfo.pCode = alignedCode.data();

  // Create the Vulkan shader module.
  if (vkCreateShaderModule(device, &createInfo, nullptr, &m_ShaderModule) !=
      VK_SUCCESS) {
    std::cerr << "[VulkanShader] Failed to create shader module: " << filepath
              << '\n';
    m_Bytecode.clear();
    return false;
  }

  m_Device = device;

  std::cout << "[VulkanShader] Loaded successfully: " << filepath << '\n';
  return true;
}

void VulkanShader::Destroy() {
  // Shader modules must be destroyed before their logical device.
  if (m_ShaderModule != VK_NULL_HANDLE) {
    vkDestroyShaderModule(m_Device, m_ShaderModule, nullptr);
    m_ShaderModule = VK_NULL_HANDLE;
  }

  m_Device = VK_NULL_HANDLE;
  m_Bytecode.clear();
}

} // namespace Aether
