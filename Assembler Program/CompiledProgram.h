#pragma once
#include "../Computer Logic Elements/Word.h"
#include <string>
#include <vector>


// A line of a compiled program: what is written, and in which memory cell
struct AssemblerLine
{
  int location;
  Word content;
};


struct CompiledProgram
{
  int startAddress = 0;
  std::vector<AssemblerLine> lines;    // empty if a line is wrong
  std::vector<std::string> errors;
};
