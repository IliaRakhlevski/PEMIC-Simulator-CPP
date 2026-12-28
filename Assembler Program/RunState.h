#pragma once


class ProgramRunning;


// The state of a run: stopped, running or paused. It decides what start, pause,
// tick and step do. The states keep no data, so one object of each serves
// all computers.
class RunState
{
public:
  virtual ~RunState() = default;

  virtual void start(ProgramRunning &run) const = 0;
  virtual void pause(ProgramRunning &run) const = 0;
  virtual void tick(ProgramRunning &run) const = 0;
  virtual void step(ProgramRunning &run) const = 0;

  static const RunState& stopped();
  static const RunState& running();
  static const RunState& paused();

protected:
  // What the states use of ProgramRunning. RunState is its friend, the derived classes are not.
  static void change(ProgramRunning &run, const RunState &state);
  static void begin(ProgramRunning &run);
  static void performTick(ProgramRunning &run);
  static void performStep(ProgramRunning &run);
};


// Not started yet, or ended. A tick or a step starts the program and pauses it.
class StoppedState : public RunState
{
public:
  void start(ProgramRunning &run) const override;
  void pause(ProgramRunning &run) const override;
  void tick(ProgramRunning &run) const override;
  void step(ProgramRunning &run) const override;
};


// The clock is expected to give the ticks
class RunningState : public RunState
{
public:
  void start(ProgramRunning &run) const override;
  void pause(ProgramRunning &run) const override;
  void tick(ProgramRunning &run) const override;
  void step(ProgramRunning &run) const override;
};


// The clock waits; the user may give single ticks or steps. start() continues.
class PausedState : public RunState
{
public:
  void start(ProgramRunning &run) const override;
  void pause(ProgramRunning &run) const override;
  void tick(ProgramRunning &run) const override;
  void step(ProgramRunning &run) const override;
};
