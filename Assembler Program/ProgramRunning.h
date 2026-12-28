#pragma once
#include "CurrentOperationString.h"
#include "CompiledProgram.h"
#include "..\Computer Logic Elements\Computer.h"
#include <Windows.h>


class ProgramRunning
{
  
  int EndAddress;
  bool progRunning;
  CompiledProgram *compiledProgram;

  void StartProgramRunning();
  void ContinueProgramRunning();

public:

  ProgramRunning(CompiledProgram *_compiledProgram);
  void LoadProgToMemory();
  void Run();
  void setProgRunning(bool value) { progRunning = value; }
  ~ProgramRunning();

};

