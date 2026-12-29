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


struct CompiledCell
{
  Word content;
  std::string error;   // empty if the text is right
};


struct CompileError
{
  std::string text;
  int line;            // in the text of the program, from 1; 0 if no line is to blame
};


struct CompiledProgram
{
  int startAddress = 0;
  std::vector<AssemblerLine> lines;    // empty if a line is wrong
  std::vector<CompileError> errors;
};
