#include <Aether/Math/Math.hpp>
#include <glm/ext/matrix_float4x4.hpp>

namespace Aether {

// Data shared between the CPU and GPU for each rendered object.
//
// These matrices are consumed by the vertex shader to transform
// vertices from local space into clip space.
struct UniformBufferObject {
  // Object space -> World space.
  glm::mat4 model{1.0f};

  // World space -> View (camera) space.
  glm::mat4 view{1.0f};

  // View space -> Clip space
  glm::mat4 projection{1.0f};
};

} // namespace Aether
