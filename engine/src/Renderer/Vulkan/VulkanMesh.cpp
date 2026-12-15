#include <Aether/Renderer/Vertex.hpp>
#include <Aether/Renderer/Vulkan/VulkanMesh.hpp>

#include <cstdint>
#include <iostream>
#include <limits>
#include <vulkan/vulkan_core.h>

namespace Aether {

VulkanMesh::~VulkanMesh() { Destroy(); };

bool VulkanMesh::Create(VkPhysicalDevice physicalDevice, VkDevice device,
                        const Mesh &mesh) {
  // Validate the Vulkan handles and CPU-side mesh geometry.
  if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE) {
    std::cerr << "[VulkanMesh] Invalid Vulkan device handles.\n";
    return false;
  }

  if (!mesh.IsValid()) {
    std::cerr << "[VulkanMesh] Cannot upload an invalid mesh.";
    return false;
  }

  // Calculate the required buffer size in bytes.
  const VkDeviceSize vertexBufferSize =
      static_cast<VkDeviceSize>(mesh.GetVertexCount() * sizeof(Vertex));

  const VkDeviceSize indexBufferSize =
      static_cast<VkDeviceSize>(mesh.GetIndexCount() * sizeof(uint32_t));

  if (vertexBufferSize == 0 || indexBufferSize == 0 ||
      mesh.GetIndexCount() > std::numeric_limits<uint32_t>::max()) {
    std::cerr << "[VulkanMesh] Invalid Mesh buffer sizes.\n";
    return false;
  }

  // Release any previouly uploaded mesh data.
  Destroy();

  // CPU accessible memory properties.
  constexpr VkMemoryPropertyFlags memoryProperties =
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  // Create the vertex buffer.
  if (!m_VertexBuffer.Create(physicalDevice, device, vertexBufferSize,
                             VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                             memoryProperties)) {
    std::cerr << "[VulkanMesh] Failed to create vertex buffer.\n";
    Destroy();
    return false;
  }

  // Upload vertex data into the vertex buffer.
  if (!m_VertexBuffer.CopyData(mesh.GetVertices().data(), vertexBufferSize)) {
    std::cerr << "[VulkanMesh] Failed to upload vertex data.\n";
    Destroy();
    return false;
  }

  // Create the index buffer.
  if (!m_IndexBuffer.Create(physicalDevice, device, indexBufferSize,
                            VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                            memoryProperties)) {
    std::cerr << "[VulkanMesh] Failed to create index buffer.\n";
    Destroy();
    return false;
  }

  // Upload index data into the index buffer.
  if (!m_IndexBuffer.CopyData(mesh.GetIndices().data(), indexBufferSize)) {
    std::cerr << "[VulkanMesh] Failed to upload index data.\n";
    Destroy();
    return false;
  }

  // Store the index count required by vkCmdDrawIndexed().
  m_IndexCount = mesh.GetIndexCount();

  std::cout << "[VulkanMesh] Mesh uploaded successfully. Vertices: "
            << mesh.GetVertexCount() << ", Indices: " << m_IndexCount << '\n';

  return true;
}

void VulkanMesh::Destroy() {
  // Release both GPU buffers.
  m_VertexBuffer.Destroy();
  m_IndexBuffer.Destroy();

  // Reset the mesh state.
  m_IndexCount = 0;
}

} // namespace Aether
