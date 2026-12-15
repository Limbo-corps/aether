
#pragma once

#include <entt/entt.hpp>

#include <cassert>
#include <utility>

namespace Aether {

class Scene;

// Entity is a lightweight, non-owning handle to an object
// stored inside a Scene's EnTT registry.
class Entity {
public:
  Entity() = default;

  // Adds a component to this entity and returns a reference to it.
  template <typename T, typename... Args> T &AddComponent(Args &&...args) {
    assert(IsValid() && "Cannot add a component to an invalid entity.");

    return m_Registry->emplace<T>(m_Handle, std::forward<Args>(args)...);
  }

  // Retrieves a reference to an existing component.
  template <typename T> T &GetComponent() {
    assert(IsValid() && "Cannot access an invalid entity.");

    return m_Registry->get<T>(m_Handle);
  }

  // Retrieves a read-only reference to an existing component.
  template <typename T> const T &GetComponent() const {
    assert(IsValid() && "Cannot access an invalid entity.");

    return m_Registry->get<T>(m_Handle);
  }

  // Checks whether this entity contains a particular component.
  template <typename T> bool HasComponent() const {
    return IsValid() && m_Registry->all_of<T>(m_Handle);
  }

  // Removes a component if it exists.
  // Returns true if the component was removed.
  template <typename T> bool RemoveComponent() {
    if (!IsValid()) {
      return false;
    }

    return m_Registry->remove<T>(m_Handle) > 0;
  }

  // Checks whether this handle still refers to a living entity.
  bool IsValid() const {
    return m_Registry != nullptr && m_Registry->valid(m_Handle);
  }

  explicit operator bool() const { return IsValid(); }

  bool operator==(const Entity &other) const {
    return m_Handle == other.m_Handle && m_Registry == other.m_Registry;
  }

  bool operator!=(const Entity &other) const { return !(*this == other); }

private:
  friend class Scene;

  // Only Scene can create an Entity from a registry handle.
  Entity(entt::entity handle, entt::registry *registry)
      : m_Handle(handle), m_Registry(registry) {}

private:
  entt::entity m_Handle{};
  entt::registry *m_Registry{nullptr};
};

} // namespace Aether
