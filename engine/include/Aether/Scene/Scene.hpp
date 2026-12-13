#pragma once

#include <Aether/Renderer/PrimitiveGenerator.hpp>
#include <Aether/Scene/Components/MeshComponent.hpp>
#include <Aether/Scene/Entity.hpp>
#include <cstddef>
#include <string>
#include <vector>
namespace Aether {

class Scene {
public:
  Scene() = default;
  ~Scene() = default;

  // A Scene owns its registry. Copying or moving it would invalidate
  // Entity handles that refer to the registry's current address.
  Scene(const Scene &) = delete;
  Scene &operator=(const Scene &) = delete;
  Scene(Scene &&) = delete;
  Scene &operator=(Scene &&) = delete;

  // Creates an entity and attaches its fundamental components.
  Entity CreateEntity(const std::string &name = "Entity");

  // Destroy's an entity and all its components.
  void DestroyEntity(Entity entity);

  // Returns the number of living entities in the scene.
  // Returns the number of living entities in this scene.
  std::size_t GetEntityCount() const { return m_EntityCount; }

  Entity CreatePrimitive(PrimitiveType type,
                         const PrimitiveParameters &parameters = {},
                         const std::string &name = "Primitive");

  // Returns handles to all currently living entities in this Scene.
  std::vector<Entity> GetEntities();

private:
  entt::registry m_Registry;

  // IDs are unique within this Scene and remain unchanged
  // during the lifetime of their corresponding entities.
  std::uint64_t m_NextEntityID{1};

  // Tracks the number of currently living entities in this scene.
  std::size_t m_EntityCount{0};
};

} // namespace Aether
