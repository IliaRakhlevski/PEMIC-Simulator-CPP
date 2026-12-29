#include "History.h"
#include <utility>


void History::add(HistoryStep step)
{
  steps.push_back(std::move(step));
  if (steps.size() > limit)
    steps.pop_front();
}


std::optional<History::Moment> History::findPrevious(StepSize size) const
{
  if (steps.empty())
    return std::nullopt;

  if (size == StepSize::MOVEMENT)
    return findPreviousMovement();

  // A pause may come before the first movement of a tick. Nobody has seen this tick yet.
  std::size_t step = steps.size() - 1;
  if (step > 0 && !steps[step].isOver && steps[step].movements == 0)
    step--;

  if (size == StepSize::COMMAND)
    while (step > 0 && !steps[step].beginsCommand)
      step--;

  return getEndOfStepBefore(step);
}


std::optional<History::Moment> History::findPreviousMovement() const
{
  bool isLastFound = false;   // the movement to cancel
  for (std::size_t step = steps.size(); step-- > 0; )
  {
    const int movements = steps[step].movements - (isLastFound ? 0 : 1);
    if (movements > 0)
      return Moment{ step, movements };
    if (steps[step].movements > 0)
      isLastFound = true;
  }
  return getBeginning();
}


// The preparation has no button of its own, it goes together with the first tick
std::optional<History::Moment> History::getEndOfStepBefore(std::size_t step) const
{
  if (step == 0 || steps[step - 1].isPreparation)
    return getBeginning();
  return Moment{ step - 1, steps[step - 1].movements };
}


std::optional<History::Moment> History::getBeginning() const
{
  if (!steps.front().isPreparation)
    return std::nullopt;
  return Moment{ 0, 0 };
}
