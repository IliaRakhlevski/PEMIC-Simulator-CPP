#pragma once
#include "../Threads/ThreadSafeQueue.h"
#include "Commands.h"
#include "Events.h"
#include <cstddef>
#include <memory>


// Connects one simulator with the one who controls it: a window or a test.
// It belongs to neither of them and must live longer than both.
struct Channel
{
  static constexpr std::size_t EVENT_LIMIT = 10000;

  ThreadSafeQueue<std::unique_ptr<Command>> commands;   // to the simulator
  ThreadSafeQueue<Event> events;                        // from the simulator

  explicit Channel(std::size_t eventLimit = EVENT_LIMIT) : events(eventLimit, canBeLost) {}
};
