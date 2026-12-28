#include "CompiledProgram.h"



void CompiledProgram::Clear()
{
  for each(auto line in compiledProgram)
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
