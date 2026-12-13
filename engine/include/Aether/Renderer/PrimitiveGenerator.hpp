#pragma once

#include <Aether/Renderer/Mesh.hpp>

#include <cstdint>
#include <memory>

namespace Aether {

enum class PrimitiveType : uint8_t {
  Cube,
  Cylinder,
};

struct PrimitiveParameters {
  float size = 1.6f;
  float radius = 0.5f;
  float height = 1.0f;

  uint32_t segments = 32;
  uint32_t rings = 16;

  uint32_t subdivisions = 1;
};

class PrimitiveGenerator {
public:
  static std::shared_ptr<Mesh>
  Generate(PrimitiveType type, const PrimitiveParameters &parameters = {});
};

} // namespace Aether
