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

  std::size_t step = steps.size() - 1;
  if (step > 0 && steps[step].isUntouched())
    step--;

  if (size == StepSize::COMMAND)
    while (step > 0 && !steps[step].beginsCommand)
      step--;

  return getEndOfStepBefore(step);
}


std::optional<History::Moment> History::findCurrent() const
{
  if (steps.empty())
    return std::nullopt;
  if (!steps.back().isUntouched())
    return getEndOf(steps.size() - 1);
  return steps.size() > 1 ? getEndOf(steps.size() - 2) : getBeginning();
}


// A change by hand counts as a movement: it is cancelled alone
std::optional<History::Moment> History::findPreviousMovement() const
{
  std::size_t step = steps.size();
  while (step > 0 && steps[step - 1].movements == 0 && steps[step - 1].changes.empty())
    step--;
  if (step == 0)
    return getBeginning();
  step--;

  Moment moment = getEndOf(step);
  const std::vector<HandChange> &changes = steps[step].changes;
  if (!changes.empty() && (changes.back().isAfterStep || changes.back().movementsBefore == moment.movements))
  {
    moment.changes--;
    return moment;
  }

  moment.movements--;
  if (moment.movements > 0)
    return moment;

  // It was the first movement of the step, so the moment belongs to an earlier step
  while (step > 0 && steps[step - 1].movements == 0 && steps[step - 1].changes.empty())
    step--;
  return step > 0 ? getEndOf(step - 1) : getBeginning();
}


History::Moment History::getEndOf(std::size_t step) const
{
  return { step, steps[step].movements, steps[step].changes.size() };
}


// The preparation has no button of its own, it goes together with the first tick
std::optional<History::Moment> History::getEndOfStepBefore(std::size_t step) const
{
  if (step == 0 || steps[step - 1].isPreparation)
    return getBeginning();
  return getEndOf(step - 1);
}


std::optional<History::Moment> History::getBeginning() const
{
  if (!steps.front().isPreparation)
    return std::nullopt;
  return Moment{ 0, 0, 0 };
}
