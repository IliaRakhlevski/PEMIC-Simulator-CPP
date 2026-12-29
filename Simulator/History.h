#pragma once
#include "../Assembler Program/ProgramRunning.h"
#include "Commands.h"
#include "Origins.h"
#include <cstddef>
#include <deque>
#include <optional>
#include <vector>


// A change by hand. It is made after some movement or after the whole step.
struct HandChange
{
  HandInput input;
  int movementsBefore;
  bool isAfterStep;
};


// One step of a run: a tick, or the preparation before the first tick
struct HistoryStep
{
  ProgramRunning::Memento before;   // the computer as it was before the step
  bool isPreparation;
  bool beginsCommand;               // or an interrupt cycle
  int commandAddress;               // the command the step belongs to, -1 if there is none yet
  Cycle cycle;
  int movements = 0;                // done so far
  bool isOver = false;
  std::vector<HandChange> changes = {};   // by hand, in the order they were made
  std::vector<Origins::Change> originChanges = {};   // to undo them

  bool isUntouched() const { return !isOver && movements == 0; }   // it only waits, nobody has seen it yet
};


// The steps of a run, to go back. It keeps the mementos but does not look into
// them. When there are too many steps, the oldest are forgotten.
class History
{
public:

  // A moment in the past: some movements of a step are done, and some changes by hand.
  // Nothing done in the preparation means that the program has not started.
  struct Moment
  {
    std::size_t step;
    int movements;
    std::size_t changes;
  };

  static constexpr std::size_t DEFAULT_LIMIT = 10000;

  explicit History(std::size_t maxSize = DEFAULT_LIMIT) : limit(maxSize) {}

  void add(HistoryStep step);
  void removeLast() { steps.pop_back(); }
  void clear() { steps.clear(); }

  bool isEmpty() const { return steps.empty(); }
  std::size_t getSize() const { return steps.size(); }
  const HistoryStep& getStep(std::size_t step) const { return steps[step]; }
  HistoryStep& getLast() { return steps.back(); }
  const HistoryStep& getLast() const { return steps.back(); }

  // Where one step back leads. Nothing if that is already forgotten.
  std::optional<Moment> findPrevious(StepSize size) const;

  // Where the run is now. Without the last step if it is still untouched.
  std::optional<Moment> findCurrent() const;

private:

  std::optional<Moment> findPreviousMovement() const;
  std::optional<Moment> getEndOfStepBefore(std::size_t step) const;
  Moment getEndOf(std::size_t step) const;
  std::optional<Moment> getBeginning() const;

  std::deque<HistoryStep> steps;
  const std::size_t limit;
};
