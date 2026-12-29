#pragma once
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>


// Passes values from some threads to others, in the order they were added.
// Every value is moved in and moved out: the threads never share it.
//
// A queue may have a limit. A full queue forgets its oldest value, so the
// thread that adds never waits, even if nobody takes. 'canForget' protects
// the values that must arrive in any case; they may exceed the limit.
template <typename T>
class ThreadSafeQueue
{
public:

  struct Batch
  {
    std::deque<T> values;
    std::size_t lostCount = 0;   // how many were forgotten since the last takeAll()
  };

  using CanForget = std::function<bool(const T&)>;

  explicit ThreadSafeQueue(std::size_t maxSize = std::numeric_limits<std::size_t>::max(),
                           CanForget canForgetValue = [](const T&) { return true; })
    : limit(maxSize), canForget(std::move(canForgetValue))
  {
    if (limit == 0)
      throw std::invalid_argument("A queue needs room for one value at least");
  }

  ThreadSafeQueue(const ThreadSafeQueue&) = delete;
  ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

  // Returns false, and adds nothing, if the queue is closed
  bool push(T value)
  {
    {
      const std::lock_guard<std::mutex> lock(queueMutex);
      if (closed)
        return false;

      values.push_back(std::move(value));
      if (values.size() > limit)
        forgetOldest();
    }
    valueAddedOrClosed.notify_one();   // after the unlock: the woken thread can go on at once
    return true;
  }

  // The oldest value, or nothing if the queue is empty. Never waits.
  std::optional<T> tryPop()
  {
    const std::lock_guard<std::mutex> lock(queueMutex);
    return takeFirst();
  }

  // Sleeps until there is a value. Nothing means: closed, no more values will come.
  std::optional<T> waitPop()
  {
    std::unique_lock<std::mutex> lock(queueMutex);
    valueAddedOrClosed.wait(lock, [this] { return closed || !values.empty(); });
    return takeFirst();
  }

  // The same, but sleeps no longer than 'time'
  std::optional<T> waitPopFor(std::chrono::milliseconds time)
  {
    std::unique_lock<std::mutex> lock(queueMutex);
    valueAddedOrClosed.wait_for(lock, time, [this] { return closed || !values.empty(); });
    return takeFirst();
  }

  // Everything at once, under one lock. Never waits.
  Batch takeAll()
  {
    Batch batch;
    const std::lock_guard<std::mutex> lock(queueMutex);
    batch.values.swap(values);
    batch.lostCount = std::exchange(lostCount, 0);
    return batch;
  }

  // Wakes all who wait. What is already in the queue can still be taken.
  void close()
  {
    {
      const std::lock_guard<std::mutex> lock(queueMutex);
      closed = true;
    }
    valueAddedOrClosed.notify_all();
  }

  // At this moment. Other threads may change it at once.
  std::size_t getSize() const
  {
    const std::lock_guard<std::mutex> lock(queueMutex);
    return values.size();
  }

  bool isClosed() const
  {
    const std::lock_guard<std::mutex> lock(queueMutex);
    return closed;
  }

private:

  // Only under the lock
  void forgetOldest()
  {
    const auto oldest = std::find_if(values.begin(), values.end(), canForget);
    if (oldest != values.end())
    {
      values.erase(oldest);
      lostCount++;
    }
  }

  // Only under the lock
  std::optional<T> takeFirst()
  {
    if (values.empty())
      return std::nullopt;

    std::optional<T> first(std::move(values.front()));
    values.pop_front();
    return first;
  }

  mutable std::mutex queueMutex;      // guards everything below
  std::condition_variable valueAddedOrClosed;    // a value was added, or the queue was closed
  std::deque<T> values;
  std::size_t lostCount = 0;
  bool closed = false;
  const std::size_t limit;
  const CanForget canForget;
};
