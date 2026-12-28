#include "AssemblerLine.h"
#include <cstdlib>




AssemblerLine::AssemblerLine(size_t location, unique_ptr<Assembler> assembler) :
  lineLocation(location), assemblerParam(std::move(assembler))
{
}


size_t AssemblerLine::getLineLocation() const
{
  return lineLocation;
}


void AssemblerLine::setLineLocation(size_t location)
{
  lineLocation = location;
}


int Assembler::getType() const
{
  return type;
}


AssemblerCommand::AssemblerCommand(int command, int addressing, size_t address, shared_ptr<PerformAssemblerCommand> perform) :
              Assembler(ASSEMBER_COMMAND), assemblerCommand(command), addressingParam(addressing),
              addressParam(address), performCommand(std::move(perform))
{
}


unique_ptr<Assembler> AssemblerCommand::copyValue() const
{
  return make_unique<AssemblerCommand>(*this);
}


void AssemblerCommand::PerformCommand(ControlUnit &cpu)
{
  if(performCommand != nullptr)
    performCommand->PerformCommand(cpu, *this);
  else
  {
    Log::writeToLog(ERROR, "PerformCommand(): NULL pointer");
    abort();
  }
}


int AssemblerCommand::getAssemblerCommand() const
{
  return assemblerCommand;
}


int AssemblerCommand::getAddressingParam() const
{
  return addressingParam;
}


size_t AssemblerCommand::getAddressParam() const
{
  return addressParam;
}


AssemblerData::AssemblerData(int number) : Assembler(ASSEMBER_DATA), numberData(number)
{
}


unique_ptr<Assembler> AssemblerData::copyValue() const
{
  return make_unique<AssemblerData>(*this);
}


int AssemblerData::getNumber() const
{
  return numberData;
}

