
#pragma once

#include <cstdint>

namespace Aether {

class Time {
public:
  // Initializes the high-resolution frame timer.
  static void Initialize();

  // Calculates and returns the time elapsed since the previous frame.
  static float Update();

  // Returns the duration of the most recently completed frame.
  static float GetDeltaTime();

private:
  static uint64_t s_PreviousFrameTime;
  static float s_DeltaTime;
};

} // namespace Aether
