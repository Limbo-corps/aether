#pragma once

namespace Aether {

// Determines whether an entity is active in the scene.
//
// Systems can use this flag to skip inactive entities.
struct ActiveComponent {
  bool active{true};
};

} // namespace Aether
