#include "Aether/Renderer/Mesh.hpp"
#include "Aether/Renderer/PrimitiveGenerator.hpp"
#include "Aether/Scene/Entity.hpp"
#include "entt/entity/fwd.hpp"
#include <Aether/Scene/Scene.hpp>

#include <Aether/Scene/Components/ActiveComponent.hpp>
#include <Aether/Scene/Components/IDComponent.hpp>
#include <Aether/Scene/Components/NameComponent.hpp>
#include <Aether/Scene/Components/TransformComponent.hpp>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace Aether {

// Creates an Entity and attaches its fundamental components.
Entity Scene::CreateEntity(const std::string &name) {
  // EnTT generates a handle containing an entity identifier
  // and a version number to help detect stale handles.
  const entt::entity handle = m_Registry.create();

  // Attach the components that every newly created Aether entity needs.
  m_Registry.emplace<IDComponent>(handle, m_NextEntityID++);
  m_Registry.emplace<NameComponent>(handle, name);
  m_Registry.emplace<TransformComponent>(handle);
  m_Registry.emplace<ActiveComponent>(handle);

  ++m_EntityCount;
  // Return an Aether Entity wrapper referencing this registry.
  return Entity{handle, &m_Registry};
}

// Destroy and entity and removes all its components.
void Scene::DestroyEntity(Entity entity) {
  // An entity can only be destroyed by the Scene that owns it.
  if (entity.m_Registry != &m_Registry || !entity.IsValid()) {
    throw std::invalid_argument(
        "Cannot destroy an invalid entity or an entity from another Scene.");
  }

  // EnTT invalidates the entity handle and removes its components.
  m_Registry.destroy(entity.m_Handle);
  --m_EntityCount;
}

Entity Scene::CreatePrimitive(PrimitiveType type,
                              const PrimitiveParameters &parameters,
                              const std::string &name) {
  // Generate the primitive's mesh geometry.
  std::shared_ptr<Mesh> mesh = PrimitiveGenerator::Generate(type, parameters);

  if (!mesh) {
    std::cerr << "[Scene] Failed to generate primitive mesh for entity: "
              << name << '\n';
    return {};
  }

  if (!mesh->IsValid()) {
    std::cerr << "[Scene] Generated invalid mesh for entity: " << name << '\n';
    return {};
  }

  // Create an entity with its fundamental scene components.
  Entity entity = CreateEntity(name);

  if (!entity.IsValid()) {
    std::cerr << "[Scene] Failed to create entity: " << name << '\n';
    return {};
  }

  // Associate the generated geometry with the entity.
  entity.AddComponent<MeshComponent>(std::move(mesh));

  std::cout << "[Scene] Created primitive entity: " << name << '\n';

  return entity;
}

std::vector<Entity> Scene::GetEntities() {
  std::vector<Entity> entities;
  entities.reserve(m_EntityCount);

  // Iterate over every entity in the registry.
  for (entt::entity handle : m_Registry.storage<entt::entity>()) {
    entities.push_back(Entity{handle, &m_Registry});
  }

  return entities;
}

} // namespace Aether
