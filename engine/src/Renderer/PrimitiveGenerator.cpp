#include <Aether/Renderer/Mesh.hpp>
#include <Aether/Renderer/PrimitiveGenerator.hpp>
#include <Aether/Renderer/Vertex.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace Aether {

namespace {
// Individual primitive generation algorithms.
// These will be implemented independently.

std::shared_ptr<Mesh> GenerateCube(const PrimitiveParameters &parameters) {
  const float half = parameters.size * 0.5f;
  const uint32_t divisions = parameters.subdivisions;

  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;

  // Each face is described by:
  // center: center position of the face
  // u:      horizontal direction across the face
  // v:      vertical direction across the face
  // color:  face color
  struct Face {
    std::array<float, 3> center;
    std::array<float, 3> u;
    std::array<float, 3> v;
    std::array<float, 3> color;
  };

  const std::array<Face, 6> faces = {{
      // Front (+Z)
      {{{0, 0, half}}, {{1, 0, 0}}, {{0, 1, 0}}, {{1, 0, 0}}},

      // Back (-Z)
      {{{0, 0, -half}}, {{-1, 0, 0}}, {{0, 1, 0}}, {{0, 1, 0}}},

      // Right (+X)
      {{{half, 0, 0}}, {{0, 0, -1}}, {{0, 1, 0}}, {{0, 0, 1}}},

      // Left (-X)
      {{{-half, 0, 0}}, {{0, 0, 1}}, {{0, 1, 0}}, {{1, 1, 0}}},

      // Top (+Y)
      {{{0, half, 0}}, {{1, 0, 0}}, {{0, 0, -1}}, {{1, 0, 1}}},

      // Bottom (-Y)
      {{{0, -half, 0}}, {{1, 0, 0}}, {{0, 0, 1}}, {{0, 1, 1}}},
  }};

  const uint32_t verticesPerSide = divisions + 1;
  const uint32_t verticesPerFace = verticesPerSide * verticesPerSide;

  vertices.reserve(6 * verticesPerFace);
  indices.reserve(6 * divisions * divisions * 6);

  for (const Face &face : faces) {
    const uint32_t baseIndex = static_cast<uint32_t>(vertices.size());

    // Generate the vertices of this face.
    for (uint32_t y = 0; y <= divisions; ++y) {
      for (uint32_t x = 0; x <= divisions; ++x) {
        const float u = -1.0f + 2.0f * x / divisions;
        const float v = -1.0f + 2.0f * y / divisions;

        const float px =
            face.center[0] + half * (face.u[0] * u + face.v[0] * v);

        const float py =
            face.center[1] + half * (face.u[1] * u + face.v[1] * v);

        const float pz =
            face.center[2] + half * (face.u[2] * u + face.v[2] * v);

        vertices.push_back(
            {px, py, pz, face.color[0], face.color[1], face.color[2]});
      }
    }

    // Connect adjacent grid vertices to form triangles.
    for (uint32_t y = 0; y < divisions; ++y) {
      for (uint32_t x = 0; x < divisions; ++x) {
        const uint32_t a = baseIndex + y * verticesPerSide + x;
        const uint32_t b = a + 1;
        const uint32_t c = a + verticesPerSide + 1;
        const uint32_t d = a + verticesPerSide;

        indices.insert(indices.end(), {a, b, c, c, d, a});
      }
    }
  }

  return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
}

std::shared_ptr<Mesh> GenerateCylinder(const PrimitiveParameters &parameters) {

  const float radius = parameters.radius;
  const float halfHeight = parameters.height * 0.5f;
  const uint32_t segments = parameters.segments;

  std::vector<Vertex> vertices;
  std::vector<uint32_t> indices;

  // Each segment contributes two vertices to the cylinder's side:
  // one at the bottom and one at the top.
  vertices.reserve((segments + 1) * 2 + segments * 2 + 2);
  indices.reserve(segments * 12);

  // Generate the cylindrical side.
  for (uint32_t i = 0; i <= segments; ++i) {
    const float angle = 2.0f * 3.14159265358979323846f * i / segments;

    const float x = radius * std::cos(angle);
    const float z = radius * std::sin(angle);

    // Bottom vertex.
    vertices.push_back({x, -halfHeight, z, 0.7f, 0.7f, 0.7f});

    // Top vertex.
    vertices.push_back({x, halfHeight, z, 0.7f, 0.7f, 0.7f});
  }

  // Connect neighboring vertical pairs to form the side triangles.
  for (uint32_t i = 0; i < segments; ++i) {
    const uint32_t bottom = i * 2;
    const uint32_t top = bottom + 1;

    const uint32_t nextBottom = bottom + 2;
    const uint32_t nextTop = bottom + 3;

    indices.insert(indices.end(),
                   {bottom, top, nextTop, nextTop, nextBottom, bottom});
  }

  // Generate independent center vertices for the caps.
  const uint32_t bottomCenter = static_cast<uint32_t>(vertices.size());

  vertices.push_back({0.0f, -halfHeight, 0.0f, 0.4f, 0.4f, 0.4f});

  const uint32_t topCenter = static_cast<uint32_t>(vertices.size());

  vertices.push_back({0.0f, halfHeight, 0.0f, 0.9f, 0.9f, 0.9f});

  // Generate separate cap vertices so their geometry is independent
  // from the cylindrical side.
  const uint32_t bottomRing = static_cast<uint32_t>(vertices.size());

  for (uint32_t i = 0; i < segments; ++i) {
    const float angle = 2.0f * 3.14159265358979323846f * i / segments;

    vertices.push_back({radius * std::cos(angle), -halfHeight,
                        radius * std::sin(angle), 0.4f, 0.4f, 0.4f});
  }

  const uint32_t topRing = static_cast<uint32_t>(vertices.size());

  for (uint32_t i = 0; i < segments; ++i) {
    const float angle = 2.0f * 3.14159265358979323846f * i / segments;

    vertices.push_back({radius * std::cos(angle), halfHeight,
                        radius * std::sin(angle), 0.9f, 0.9f, 0.9f});
  }

  // Triangulate the bottom and top caps.
  for (uint32_t i = 0; i < segments; ++i) {
    const uint32_t next = (i + 1) % segments;

    // Bottom cap: faces downward.
    indices.insert(indices.end(),
                   {bottomCenter, bottomRing + i, bottomRing + next});

    // Top cap: faces upward.
    indices.insert(indices.end(), {topCenter, topRing + next, topRing + i});
  }

  return std::make_shared<Mesh>(std::move(vertices), std::move(indices));
}
} // namespace

std::shared_ptr<Mesh>
PrimitiveGenerator::Generate(PrimitiveType type,
                             const PrimitiveParameters &parameters) {
  // Reject invalid dimensions.
  if (parameters.size <= 0.0f || parameters.radius <= 0.0f ||
      parameters.height <= 0.0f) {
    return nullptr;
  }

  // Geometry requiring circular tessellation needs enough segments.
  if (parameters.segments < 3 || parameters.rings < 2 ||
      parameters.subdivisions < 1) {
    return nullptr;
  }

  switch (type) {
  case PrimitiveType::Cube:
    if (parameters.size <= 0.0f || parameters.subdivisions < 1) {
      return nullptr;
    }

    return GenerateCube(parameters);

  case PrimitiveType::Cylinder:
    if (parameters.radius <= 0.0f || parameters.height <= 0.0f ||
        parameters.segments < 3) {
      return nullptr;
    }

    return GenerateCylinder(parameters);
  }

  return nullptr;

  return nullptr;
}

} // namespace Aether
