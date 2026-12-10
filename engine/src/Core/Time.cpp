#include <Aether/Core/Time.hpp>

#include <SDL3/SDL_time.h>
#include <SDL3/SDL_timer.h>
#include <cstdint>

namespace Aether {

// Stores the performance counter value from the previous frame.
uint64_t Time::s_PreviousFrameTime = 0;

// Stores the elapsed time between frames, in seconds.
float Time::s_DeltaTime = 0.0f;

void Time::Initialize() {
  // Capture the initial performance counter value.
  s_PreviousFrameTime = SDL_GetPerformanceCounter();

  // The first frame has no previous frame to compare against.
  s_DeltaTime = 0.0f;
}

float Time::Update() {
  // Retrive the current high-resolution performance counter.
  const uint64_t currentFrameTime = SDL_GetPerformanceCounter();

  // Calculate elapsed time and convert it into seconds
  s_DeltaTime = static_cast<float>(currentFrameTime - s_PreviousFrameTime) /
                static_cast<float>(SDL_GetPerformanceFrequency());

  // save the current timestamp for the next frame.
  s_PreviousFrameTime = currentFrameTime;

  return s_DeltaTime;
}

float Time::GetDeltaTime() { return s_DeltaTime; }

} // namespace Aether
