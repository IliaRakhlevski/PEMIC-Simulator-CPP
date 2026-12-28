#include "CompiledProgram.h"



void CompiledProgram::Clear()
{
  for (auto line : compiledProgram)
    delete line;

  compiledProgram.clear();
  Errors.clear();
}


CompiledProgram::CompiledProgram()
{
}


CompiledProgram::~CompiledProgram()
{
  Clear();
}
