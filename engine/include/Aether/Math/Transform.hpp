#pragma once

#include <Aether/Math/Math.hpp>

namespace Aether {
// Represents an object's transformation in 3D world space.
//
// Every object can have:
//   - Position: Where the object is located.
//   - Rotation: How the object is oriented.
//   - Scale:    How large or small the object is.
struct Transform {
  // Translation along the X, Y and Z axes.
  glm::vec3 position{0.0f};

  // Rotation around the X, Y and Z axes.
  // Angles are expressed in radians.
  glm::vec3 rotation{0.0f};

  // Scale along the X, Y and Z axes.
  // (1, 1, 1) represents the original size.
  glm::vec3 scale{1.0f};

  // Combines translation, rotation and scaling
  // into a single model matrix.
  glm::mat4 GetModelMatrix() const {
    // Start with an identity matrix.
    glm::mat4 model{1.0f};

    // Apply translation.
    model = glm::translate(model, position);

    // Apply rotation around each axis.
    model = glm::rotate(model, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));

    model = glm::rotate(model, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));

    model = glm::rotate(model, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));

    // Apply scaling.
    model = glm::scale(model, scale);

    return model;
  }
};
} // namespace Aether
