#pragma once

#include <cstdint>

namespace Aether {

// A stable identifier for an entity.
//
// Unlike an EnTT entity handle, this ID is intended to remain
// consistent when a scene is serialized and loaded again.
struct IDComponent {
  std::uint64_t id{0};
};

} // namespace Aether
