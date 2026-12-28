#include "RunState.h"
#include "ProgramRunning.h"


const RunState& RunState::stopped()
{
  static const StoppedState state;
  return state;
}


const RunState& RunState::running()
{
  static const RunningState state;
  return state;
}


const RunState& RunState::paused()
{
  static const PausedState state;
  return state;
}


void RunState::change(ProgramRunning &run, const RunState &state)
{
  run.state = &state;
}


void RunState::begin(ProgramRunning &run)
{
  run.begin();
}


void RunState::performTick(ProgramRunning &run)
{
  run.performTick();
}


void RunState::performStep(ProgramRunning &run)
{
  run.performStep();
}


void StoppedState::start(ProgramRunning &run) const
{
  change(run, running());
  begin(run);
}


void StoppedState::pause(ProgramRunning&) const
{
}


void StoppedState::tick(ProgramRunning &run) const
{
  change(run, paused());
  begin(run);
  performTick(run);
}


void StoppedState::step(ProgramRunning &run) const
{
  change(run, paused());
  begin(run);
  performStep(run);
}


void RunningState::start(ProgramRunning&) const
{
}


void RunningState::pause(ProgramRunning &run) const
{
  change(run, paused());
}


void RunningState::tick(ProgramRunning &run) const
{
  performTick(run);
}


void RunningState::step(ProgramRunning &run) const
{
  performStep(run);
}


void PausedState::start(ProgramRunning &run) const
{
  change(run, running());
}


void PausedState::pause(ProgramRunning&) const
{
}


void PausedState::tick(ProgramRunning &run) const
{
  performTick(run);
}


void PausedState::step(ProgramRunning &run) const
{
  performStep(run);
}
