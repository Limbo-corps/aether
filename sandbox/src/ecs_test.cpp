
#include <Aether/Scene/Scene.hpp>

#include <Aether/Scene/Components/ActiveComponent.hpp>
#include <Aether/Scene/Components/IDComponent.hpp>
#include <Aether/Scene/Components/NameComponent.hpp>
#include <Aether/Scene/Components/TransformComponent.hpp>

#include <cassert>
#include <iostream>
#include <string>

namespace {

// A temporary custom component used to verify that
// arbitrary component types can be attached to entities.
struct TestComponent {
  int value{42};
};

} // namespace

int main() {
  std::cout << "===== Aether ECS Tests =====\n";

  Aether::Scene scene;

  // Test 1: Entity creation.
  Aether::Entity player = scene.CreateEntity("Player");
  Aether::Entity camera = scene.CreateEntity("Camera");

  assert(player.IsValid());
  assert(camera.IsValid());
  assert(scene.GetEntityCount() == 2);

  std::cout << "[PASS] Entity creation\n";

  // Test 2: Default components.
  assert(player.HasComponent<Aether::IDComponent>());
  assert(player.HasComponent<Aether::NameComponent>());
  assert(player.HasComponent<Aether::TransformComponent>());
  assert(player.HasComponent<Aether::ActiveComponent>());

  std::cout << "[PASS] Default components\n";

  // Test 3: Component data retrieval.
  auto &name = player.GetComponent<Aether::NameComponent>();
  assert(name.name == "Player");

  auto &transform = player.GetComponent<Aether::TransformComponent>();
  assert(transform.transform.position.x == 0.0f);

  std::cout << "[PASS] Component data retrieval\n";

  // Test 4: Adding a custom component.
  auto &test = player.AddComponent<TestComponent>();
  test.value = 100;

  assert(player.HasComponent<TestComponent>());
  assert(player.GetComponent<TestComponent>().value == 100);

  std::cout << "[PASS] Custom component addition\n";

  // Test 5: Component removal.
  const bool removed = player.RemoveComponent<TestComponent>();

  assert(removed);
  assert(!player.HasComponent<TestComponent>());

  std::cout << "[PASS] Component removal\n";

  // Test 6: Stable IDs are unique within this scene.
  const auto playerID = player.GetComponent<Aether::IDComponent>().id;

  const auto cameraID = camera.GetComponent<Aether::IDComponent>().id;

  assert(playerID != cameraID);

  std::cout << "[PASS] Unique entity IDs\n";

  // Test 7: Entity destruction.
  scene.DestroyEntity(player);

  assert(!player.IsValid());
  assert(camera.IsValid());
  assert(scene.GetEntityCount() == 1);

  std::cout << "[PASS] Entity destruction\n";

  std::cout << "\nAll ECS tests passed!\n";

  return 0;
}
