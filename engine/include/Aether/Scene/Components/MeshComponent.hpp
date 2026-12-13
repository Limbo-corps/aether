
#pragma once

#include <Aether/Renderer/Mesh.hpp>

#include <memory>

namespace Aether {

struct MeshComponent {
  // Shared reference to the mesh geometry used by this entity.
  std::shared_ptr<Mesh> mesh;

  MeshComponent() = default;

  explicit MeshComponent(std::shared_ptr<Mesh> mesh) : mesh(std::move(mesh)) {}
};

} // namespace Aether
