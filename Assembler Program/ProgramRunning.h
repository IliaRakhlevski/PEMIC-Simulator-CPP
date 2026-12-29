#pragma once
#include "../Computer Logic Elements/Computer.h"
#include "../Computer Logic Elements/ControlUnit.h"
#include "../Observer/ISimulatorObserver.h"
#include "CompiledProgram.h"
#include "RunState.h"
#include <vector>


// Runs one program on one computer, tick by tick. It knows nothing about real
// time: a loop, a timer or a button outside calls tick().
class ProgramRunning
{
  friend class RunState;

  Computer &computer;
  ControlUnit cpu;
  CompiledProgram program;
  std::vector<ISimulatorObserver*> observers;   // not owned, removed at the end

  const RunState *state = &RunState::stopped();   // never null, not owned

  void begin();
  void end();
  void performTick();
  void performStep();
  bool beginCycle();   // before t0: false if there is no command to fetch

public:

  // All that is needed to return to a moment of the run. Only ProgramRunning
  // can look inside; whoever keeps a memento can only give it back.
  class Memento
  {
    friend class ProgramRunning;

    ComputerState computer;
    ControlUnit::State cpu;
    const RunState *state = nullptr;
    std::vector<CellChange> cellChanges;   // made after this moment, before the next memento

    Memento() = default;
  };

  // The computer must live at least as long as this object
  ProgramRunning(Computer &usedComputer, CompiledProgram compiledProgram);
  ~ProgramRunning();

  ProgramRunning(const ProgramRunning&) = delete;
  ProgramRunning& operator=(const ProgramRunning&) = delete;

  // The observer is told about everything from now on. It must live at
  // least as long as this object. Add observers before loadProgToMemory().
  void addObserver(ISimulatorObserver &observer);

  void loadProgToMemory();   // also stops the run

  void start() { state->start(*this); }   // from the beginning, or on after a pause
  void pause() { state->pause(*this); }
  void tick() { state->tick(*this); }     // one tick
  void step() { state->step(*this); }     // ticks to the end of the command or of the interrupt cycle

  void run();   // start() and ticks at full speed until the end or a pause

  bool isRunning() const { return state == &RunState::running(); }
  bool isPaused() const { return state == &RunState::paused(); }
  bool isStopped() const { return state == &RunState::stopped(); }

  // The mementos are a chain: complete the last one before the next is created or
  // before going back, and restore them one after another, beginning with the last.
  Memento createMemento();
  void completeMemento(Memento &memento);
  void restore(const Memento &memento);

  const ControlUnit& getControlUnit() const { return cpu; }   // the cycle and the tick
};
