#pragma once
#include <algorithm>
#include <chrono>
#include <optional>


// Says how long to wait before the next movement. It does not wait itself.
class Clock
{
  using Time = std::chrono::steady_clock;

  std::chrono::milliseconds delay{ 0 };
  std::optional<Time::time_point> lastMovement;   // nothing: the next one may come at once

public:

  void setDelay(std::chrono::milliseconds newDelay) { delay = std::max(newDelay, std::chrono::milliseconds(0)); }

  void movementDone() { lastMovement = Time::now(); }
  void reset() { lastMovement.reset(); }

  // A new delay counts from the last movement too, so it works at once
  std::chrono::milliseconds getTimeLeft() const
  {
    if (!lastMovement)
      return std::chrono::milliseconds(0);

    const auto left = std::chrono::ceil<std::chrono::milliseconds>(*lastMovement + delay - Time::now());
    return std::max(left, std::chrono::milliseconds(0));
  }
};
