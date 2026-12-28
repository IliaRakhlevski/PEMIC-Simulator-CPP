#pragma once
#include "CompiledProgram.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Observer/ISimulatorObserver.h"
#include <vector>


class ProgramRunning
{
  
  int EndAddress;
  bool progRunning;
  CompiledProgram compiledProgram;
  std::vector<ISimulatorObserver*> observers;   // not owned, removed at the end

  void StartProgramRunning();
  void ContinueProgramRunning();

public:

  explicit ProgramRunning(CompiledProgram _compiledProgram);
  ProgramRunning(const ProgramRunning&) = delete;
  ProgramRunning& operator=(const ProgramRunning&) = delete;

  // The observer is told about everything from now on. It must live at
  // least as long as this object. Add observers before LoadProgToMemory().
  void add_observer(ISimulatorObserver &observer);

  void LoadProgToMemory();
  void Run();
  void setProgRunning(bool value) { progRunning = value; }
  ~ProgramRunning();

};

