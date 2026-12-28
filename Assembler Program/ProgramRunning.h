#pragma once
#include "../Computer Logic Elements/Computer.h"
#include "../Computer Logic Elements/ControlUnit.h"
#include "../Observer/ISimulatorObserver.h"
#include "CompiledProgram.h"
#include <vector>


class ProgramRunning
{
  Computer &computer;
  ControlUnit cpu;
  CompiledProgram program;
  std::vector<ISimulatorObserver*> observers;   // not owned, removed at the end

  void startProgramRunning();
  void continueProgramRunning();

public:

  // The computer must live at least as long as this object
  ProgramRunning(Computer &usedComputer, CompiledProgram compiledProgram);
  ~ProgramRunning();

  ProgramRunning(const ProgramRunning&) = delete;
  ProgramRunning& operator=(const ProgramRunning&) = delete;

  // The observer is told about everything from now on. It must live at
  // least as long as this object. Add observers before loadProgToMemory().
  void addObserver(ISimulatorObserver &observer);

  void loadProgToMemory();
  void run();
};
