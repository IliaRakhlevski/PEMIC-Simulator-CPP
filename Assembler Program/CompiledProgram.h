#pragma once
#include "AssemblerLine.h"
#include <string>
#include <vector>

class CompiledProgram
{
public:
  vector<string> Errors;
  int startAddress;
  int numLines;
  int numErrors;
  vector<AssemblerLine*> compiledProgram;

  void Clear();

  CompiledProgram();
  ~CompiledProgram();
};

