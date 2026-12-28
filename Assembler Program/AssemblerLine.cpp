#include "AssemblerLine.h"
#include "PerformAssemblerCommand.h"
#include <stdexcept>
#include <utility>


AssemblerCommand::AssemblerCommand(Opcode commandOpcode, Addressing commandAddressing, int commandAddress,
                                   std::shared_ptr<const PerformAssemblerCommand> commandPerformer,
                                   std::string commandText) :
  opcode(commandOpcode), addressing(commandAddressing), address(commandAddress),
  performer(std::move(commandPerformer)), text(std::move(commandText))
{
}


std::unique_ptr<Assembler> AssemblerCommand::copyValue() const
{
  return std::make_unique<AssemblerCommand>(*this);
}


int AssemblerCommand::getNumber() const
{
  throw std::logic_error("The command '" + text + "' is used as a number");
}


void AssemblerCommand::performCommand(ControlUnit &cpu) const
{
  performer->performCommand(cpu, *this);
}


std::unique_ptr<Assembler> AssemblerData::copyValue() const
{
  return std::make_unique<AssemblerData>(*this);
}


AssemblerLine::AssemblerLine(int lineLocation, std::unique_ptr<Assembler> lineContent) :
  location(lineLocation), content(std::move(lineContent))
{
}
