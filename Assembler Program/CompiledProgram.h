#pragma once
#include "AssemblerLine.h"
#include <string>
#include <vector>


struct CompiledProgram
{
  int startAddress = 0;
  std::vector<AssemblerLine> lines;    // empty if a line is wrong
  std::vector<std::string> errors;
};
