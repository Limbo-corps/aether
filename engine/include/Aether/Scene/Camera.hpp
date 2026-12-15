#pragma once

#include <Aether/Math/Math.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

namespace Aether {

enum class CameraMovement { Forward, Backward, Left, Right, Up, Down };

class Camera {
public:
  // Camera position in the world space.
  glm::vec3 position{0.0f, 0.0f, 3.0f};

  // Point in the world the camera looks at.
  glm::vec3 target{0.0f, 0.0f, 0.0f};

  // Defines which direction is considered upwards.
  glm::vec3 up{0.0f, 1.0f, 0.0f};

  // Camera orientation, expressed as Euler angles in degrees.
  float yaw = -90.0f;
  float pitch = 0.0f;

  // Free-fly camera movement settings.
  float movementSpeed = 5.0f;
  float mouseSensitivity = 0.1f;

  // Perspective projection settings.
  float fieldOfView = glm::radians(45.0f);
  float aspectRatio = 16.0f / 9.0f;
  float nearPlane = 0.1f;
  float farPlane = 100.0f;

  // Converts world coordinates into camera space using the
  // camera's current position and orientation.
  glm::mat4 GetViewMatrix() const {
    return glm::lookAt(position, position + GetForwardDirection(), up);
  }

  // Converts camera-space coordinates into clip space.
  glm::mat4 GetProjectionMatrix() const {
    glm::mat4 projection =
        glm::perspective(fieldOfView, aspectRatio, nearPlane, farPlane);

    // Vulkan uses a downward positive viewport convention
    // in our current renderer setup.
    // Flip Y to correct the projection.
    projection[1][1] *= -1.0f;

    return projection;
  }

  // Calculates the forward direction from the camera's yaw and pitch.
  glm::vec3 GetForwardDirection() const {
    glm::vec3 direction{};

    direction.x = glm::cos(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

    direction.y = glm::sin(glm::radians(pitch));

    direction.z = glm::sin(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

    return glm::normalize(direction);
  }

  // Calculates the camera's right direction.
  glm::vec3 GetRightDirection() const {
    return glm::normalize(glm::cross(GetForwardDirection(), up));
  }

  // Rotates the camera based on mouse movement.
  void ProcessMouseMovement(float xOffset, float yOffset) {
    xOffset *= mouseSensitivity;
    yOffset *= mouseSensitivity;

    yaw += xOffset;
    pitch -= yOffset;

    // Prevent the camera from flipping when looking vertically.
    if (pitch > 89.0f)
      pitch = 89.0f;

    if (pitch < -89.0f)
      pitch = -89.0f;
  }

  // Moves the camera in the requested direction.
  // deltaTime makes movement independent of frame rate.
  void ProcessKeyboard(CameraMovement direction, float deltaTime) {
    const float velocity = movementSpeed * deltaTime;
    const glm::vec3 forward = GetForwardDirection();
    const glm::vec3 right = GetRightDirection();

    switch (direction) {
    case CameraMovement::Forward:
      position += forward * velocity;
      break;

    case CameraMovement::Backward:
      position -= forward * velocity;
      break;

    case CameraMovement::Left:
      position -= right * velocity;
      break;

    case CameraMovement::Right:
      position += right * velocity;
      break;

    case CameraMovement::Up:
      position += up * velocity;
      break;

    case CameraMovement::Down:
      position -= up * velocity;
      break;
    }
  }

  // Moves the camera parallel to the view plane.
  // Positive X pans right; positive Y pans upwards.
  void ProcessPan(float xOffset, float yOffset) {
    const float distance = movementSpeed * 0.0025f;

    const glm::vec3 right = GetRightDirection();
    const glm::vec3 cameraUp =
        glm::normalize(glm::cross(right, GetForwardDirection()));

    position -= right * (xOffset * distance);
    position += cameraUp * (yOffset * distance);
  }

  // Moves the camera forward or backward along its view direction.
  // Positive amount zooms in; negative amount zooms out.
  void ProcessZoom(float amount) { position += GetForwardDirection() * amount; }
};
} // namespace Aether
