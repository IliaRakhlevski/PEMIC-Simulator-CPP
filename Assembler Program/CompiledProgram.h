#pragma once
#include "AssemblerLine.h"
#include <memory>
#include <string>
#include <vector>

class CompiledProgram
{
public:
  vector<string> Errors;
  int startAddress = 0;
  int numLines = 0;
  int numErrors = 0;
  vector<unique_ptr<AssemblerLine>> compiledProgram;
};

