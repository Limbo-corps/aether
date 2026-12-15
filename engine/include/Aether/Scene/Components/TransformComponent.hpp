#pragma once

#include <Aether/Math/Transform.hpp>

namespace Aether {

// Stores an entity's position, rotation and scale.
//
// Transform provides the underlying mathematical operations,
// including model matrix calculation.
struct TransformComponent {
  Transform transform{};
};

} // namespace Aether
