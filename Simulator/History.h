#pragma once
#include "../Assembler Program/ProgramRunning.h"
#include "Commands.h"
#include <cstddef>
#include <deque>
#include <optional>


// One step of a run: a tick, or the preparation before the first tick
struct HistoryStep
{
  ProgramRunning::Memento before;   // the computer as it was before the step
  bool isPreparation;
  bool beginsCommand;               // or an interrupt cycle
  int commandAddress;               // the command the step belongs to, -1 if there is none yet
  int movements = 0;                // done so far
  bool isOver = false;
};


// The steps of a run, to go back. It keeps the mementos but does not look into
// them. When there are too many steps, the oldest are forgotten.
class History
{
public:

  // A moment in the past: right after some movements of some step
  struct Moment
  {
    std::size_t step;
    int movements;       // 0 with the first step: the program has not started
  };

  static constexpr std::size_t DEFAULT_LIMIT = 10000;

  explicit History(std::size_t maxSize = DEFAULT_LIMIT) : limit(maxSize) {}

  void add(HistoryStep step);
  void removeLast() { steps.pop_back(); }
  void clear() { steps.clear(); }

  bool isEmpty() const { return steps.empty(); }
  std::size_t getSize() const { return steps.size(); }
  HistoryStep& getLast() { return steps.back(); }
  const HistoryStep& getLast() const { return steps.back(); }

  // Where one step back leads. Nothing if that is already forgotten.
  std::optional<Moment> findPrevious(StepSize size) const;

private:

  std::optional<Moment> findPreviousMovement() const;
  std::optional<Moment> getEndOfStepBefore(std::size_t step) const;
  std::optional<Moment> getBeginning() const;

  std::deque<HistoryStep> steps;
  const std::size_t limit;
};
