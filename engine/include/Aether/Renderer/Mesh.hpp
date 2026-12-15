
#pragma once

#include <Aether/Renderer/Vertex.hpp>

#include <cstdint>
#include <utility>
#include <vector>

namespace Aether {

/**
 * @brief Represents the geometry of a 3D object.
 *
 * A mesh contains two important pieces of information:
 *
 * 1. Vertices:
 *    The actual points that define the object's geometry.
 *
 * 2. Indices:
 *    References to vertices that tell the renderer how to
 *    connect those points to form triangles.
 *
 * This class stores data in CPU memory only.
 * It does not create or manage Vulkan resources.
 *
 * GPU resources will be handled separately by VulkanMesh.
 */
class Mesh {
public:
  // Creates an empty mesh.
  Mesh() = default;

  /**
   * @brief Creates a mesh using supplied vertex and index data.
   *
   * Parameters are passed by value and then moved into the
   * member variables.
   *
   * std::move allows us to transfer ownership of the vectors
   * instead of unnecessarily copying all their elements.
   */
  Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices)
      : m_Vertices(std::move(vertices)), m_Indices(std::move(indices)) {}

  /**
   * @brief Returns all vertices belonging to this mesh.
   *
   * We return a const reference to avoid copying the vector.
   * const prevents the caller from modifying our vertex data
   * through this reference.
   */
  const std::vector<Vertex> &GetVertices() const { return m_Vertices; }

  /**
   * @brief Returns the index data.
   *
   * Each index identifies a vertex in m_Vertices.
   */
  const std::vector<uint32_t> &GetIndices() const { return m_Indices; }

  // Returns the number of vertices.
  uint32_t GetVertexCount() const {
    return static_cast<uint32_t>(m_Vertices.size());
  }

  // Returns the number of indices.
  uint32_t GetIndexCount() const {
    return static_cast<uint32_t>(m_Indices.size());
  }

  /**
   * @brief Checks whether this mesh contains valid geometry.
   *
   * A valid mesh must:
   * - Contain at least one vertex.
   * - Contain at least one index.
   * - Have every index refer to an existing vertex.
   */
  bool IsValid() const {

    if (m_Vertices.empty() || m_Indices.empty()) {
      return false;
    }

    for (uint32_t index : m_Indices) {

      // An index must be smaller than the vertex count.
      if (index >= m_Vertices.size()) {
        return false;
      }
    }

    return true;
  }

private:
  // CPU-side vertex data describing the geometry.
  std::vector<Vertex> m_Vertices;

  // CPU-side index data describing how vertices form triangles.
  std::vector<uint32_t> m_Indices;
};

} // namespace Aether
