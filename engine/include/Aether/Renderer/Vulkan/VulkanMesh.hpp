#pragma once

#include <Aether/Renderer/Mesh.hpp>
#include <Aether/Renderer/Vulkan/VulkanBuffer.hpp>

#include <cstdint>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

namespace Aether {

class VulkanMesh {
public:
  VulkanMesh() = default;
  ~VulkanMesh();

  // Vulkan resources have unique ownership and cannot be copied.
  VulkanMesh(const VulkanMesh &) = delete;
  VulkanMesh &operator=(const VulkanMesh &) = delete;

  // Uploads CPU side mesh geometry into GPU buffers.
  bool Create(VkPhysicalDevice physicalDevice, VkDevice device,
              const Mesh &mesh);

  // Releases the GPU buffers.
  void Destroy();

  // Returns the vertex buffer.
  VkBuffer GetVertexBuffer() const { return m_VertexBuffer.GetHandle(); }

  // Returns the index buffer.
  VkBuffer GetIndexBuffer() const { return m_IndexBuffer.GetHandle(); }

  // Returns the number of indices used for drawing.
  uint32_t GetIndexCount() const { return m_IndexCount; }

  bool IsValid() const {
    return m_IndexCount > 0 && m_VertexBuffer.GetHandle() != VK_NULL_HANDLE &&
           m_IndexBuffer.GetHandle() != VK_NULL_HANDLE;
  }

private:
  VulkanBuffer m_VertexBuffer;
  VulkanBuffer m_IndexBuffer;

  uint32_t m_IndexCount = 0;
};

} // namespace Aether
