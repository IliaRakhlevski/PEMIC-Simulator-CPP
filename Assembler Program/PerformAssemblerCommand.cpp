#include "PerformAssemblerCommand.h"
#include "AssemblerLine.h"
#include "../ALU Operations/DataOperation.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Computer Logic Elements/ControlUnit.h"


void PerformAssemblerCommandHLT::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandIRET::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandSHL::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.performALUCommand(command, "Execute SHL command");
}


void PerformAssemblerCommandADD::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.performALUCommand(command, "Execute ADD command");
}


void PerformAssemblerCommandAND::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandCMP::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.performALUCommand(command, "Execute CMP command");
}


void PerformAssemblerCommandIN::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandJE::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.setCurrentOperString("    ", "Execute JE command");

  if (cpu.getComputer().m_RegZ.getNumber() == 1)
  {
    const std::string message = "Z = 1: Perform jump to address " + std::to_string(command.getAddress());
    cpu.setCurrentOperString("        ", message);
    cpu.setPC(command.getAddress(), { &cpu.getComputer().m_RegIR });
  }
  else
  {
    cpu.setCurrentOperString("        ", "Z = 0: NOT perform jump");
  }
}


void PerformAssemblerCommandJG::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.setCurrentOperString("    ", "Execute JG command");

  if (cpu.getComputer().m_RegO.getNumber() == cpu.getComputer().m_RegS.getNumber()
    && cpu.getComputer().m_RegZ.getNumber() == 0)
  {
    const std::string message = "O = S and Z = 0: Perform jump to address " + std::to_string(command.getAddress());
    cpu.setCurrentOperString("        ", message);
    cpu.setPC(command.getAddress(), { &cpu.getComputer().m_RegIR });
  }
  else
  {
    std::string message;
    if (cpu.getComputer().m_RegO.getNumber() != cpu.getComputer().m_RegS.getNumber())
    {
      message = "O is not equal to S";
    }
    if (cpu.getComputer().m_RegZ.getNumber() == 1)
    {
      if (!message.empty())
        message += ", ";
      message += "Z = 1";
    }
    message += ": NOT perform jump";
    cpu.setCurrentOperString("        ", message);
  }
}


void PerformAssemblerCommandJL::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.setCurrentOperString("    ", "Execute JL command");

  if (cpu.getComputer().m_RegO.getNumber() != cpu.getComputer().m_RegS.getNumber()
    && cpu.getComputer().m_RegZ.getNumber() == 0)
  {
    const std::string message = "O is not equal S and Z = 0: Perform jump to address " + std::to_string(command.getAddress());
    cpu.setCurrentOperString("        ", message);
    cpu.setPC(command.getAddress(), { &cpu.getComputer().m_RegIR });
  }
  else
  {
    std::string message;
    if (cpu.getComputer().m_RegO.getNumber() == cpu.getComputer().m_RegS.getNumber())
    {
      message = "O is equal to S";
    }
    if (cpu.getComputer().m_RegZ.getNumber() == 1)
    {
      if (!message.empty())
        message += ", ";
      message += "Z = 1";
    }
    message += ": NOT perform jump";
    cpu.setCurrentOperString("        ", message);
  }
}


void PerformAssemblerCommandJMP::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.setCurrentOperString("    ", "Execute JMP command");

  cpu.setPC(command.getAddress(), { &cpu.getComputer().m_RegIR });
}


void PerformAssemblerCommandLDA::performCommand(ControlUnit &cpu, const AssemblerCommand&) const
{
  cpu.setCurrentOperString("    ", "Execute LDA command");
  cpu.setMAR();
  cpu.moveDataFromMemToMBR();

  // copy value from MBR to A
  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'A'",
    computer.m_RegMBR, computer.m_RegA);
}


void PerformAssemblerCommandLDX::performCommand(ControlUnit &cpu, const AssemblerCommand&) const
{
  cpu.setCurrentOperString("    ", "Execute LDX command");
  cpu.setMAR();
  cpu.moveDataFromMemToMBR();

  // copy value (15 bits) from MBR to X
  Data data(DATA_REG_SIZE);
  data.setNumber(cpu.getComputer().m_RegMBR.getNumber());
  data.clearBits(15, 23);
  const int value = data.getNumber();

  cpu.setNumber("Copy value " + std::to_string(value) + " from register 'MBR' (first 15 bits) to register 'X'",
    { &cpu.getComputer().m_RegMBR }, cpu.getComputer().m_RegX, value);
}


void PerformAssemblerCommandLDSW::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandOR::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandOUT::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandSTA::performCommand(ControlUnit &cpu, const AssemblerCommand&) const
{
  cpu.setCurrentOperString("    ", "Execute STA command");

  cpu.setMAR();

  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegA.getValueText() + " from register 'A' to register 'MBR'",
    computer.m_RegA, computer.m_RegMBR);

  cpu.moveDataFromMBRToMem();
}


void PerformAssemblerCommandSTSW::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandSTX::performCommand(ControlUnit&, const AssemblerCommand&) const
{
}


void PerformAssemblerCommandSUB::performCommand(ControlUnit &cpu, const AssemblerCommand &command) const
{
  cpu.performALUCommand(command, "Execute SUB command");
}