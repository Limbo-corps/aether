#pragma once

#include <glm/common.hpp>
#include <glm/ext/scalar_common.hpp>
#include <glm/trigonometric.hpp>
#define GLM_ENABLE_EXPERIMENTAL

#include <Aether/Math/Math.hpp>
#include <glm/ext/quaternion_trigonometric.hpp>
#include <glm/fwd.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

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

  // Convert the stored Euler angles into a quaternion.
  //
  // The quternion represenets the same rotation as:
  // Rx * Ry * Rz
  glm::quat GetRotationQuaternion() const {
    const glm::quat rotationX =
        glm::angleAxis(rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::quat rotationY =
        glm::angleAxis(rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::quat rotationZ =
        glm::angleAxis(rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));

    return glm::normalize(rotationX * rotationY * rotationZ);
  }

  // Set rotation from a quaternion.
  void SetRotationQuaternion(const glm::quat &quaternion) {
    const glm::mat4 matrix = glm::mat4_cast(glm::normalize(quaternion));

    // Matrix convension: Rx * Ry * Rz
    const float sinY = glm::clamp(matrix[2][0], -1.0f, 1.0f);

    const float y = glm::asin(sinY);

    float x;
    float z;

    if (glm::abs(glm::cos(y)) > 0.0001f) {
      x = glm::atan(-matrix[2][1], matrix[2][2]);
      z = glm::atan(-matrix[1][0], matrix[0][0]);
    } else {
      // Gimbal-lock fallback.
      x = glm::atan(matrix[0][1], matrix[1][1]);
      z = 0.0f;
    }

    rotation = glm::vec3(x, y, z);
  }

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
