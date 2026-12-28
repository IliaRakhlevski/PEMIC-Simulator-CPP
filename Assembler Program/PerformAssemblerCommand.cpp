#include "PerformAssemblerCommand.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Computer Logic Elements/ControlUnit.h"
#include <array>
#include <map>
#include <memory>
#include <string>


namespace
{
  using Flags = std::array<ComputerLogicBuffer*, SW_REG_SIZE>;

  // the flags SW consists of, from bit 0 to bit 4
  Flags getFlags(Computer &computer)
  {
    return { &computer.m_RegS, &computer.m_RegC, &computer.m_RegO, &computer.m_RegZ, &computer.m_RegM };
  }


  void jump(ControlUnit &cpu, const Word &command)
  {
    cpu.setPC(command.getAddress(), { &cpu.getComputer().m_RegIR });
  }


  void jumpBecause(ControlUnit &cpu, const Word &command, const std::string &condition)
  {
    cpu.setCurrentOperString("        ",
      condition + ": Perform jump to address " + std::to_string(command.getAddress()));
    jump(cpu, command);
  }


  // JG and JL: both need Z = 0 and compare O with S.
  // 'condition' says why the jump is performed, 'opposite' what is wrong with O and S if it is not.
  void jumpAfterComparison(ControlUnit &cpu, const Word &command, bool isConditionTrue,
                           const std::string &condition, const std::string &opposite)
  {
    const bool isZero = cpu.getComputer().m_RegZ.getNumber() == 1;
    if (isConditionTrue && !isZero)
    {
      jumpBecause(cpu, command, condition + " and Z = 0");
      return;
    }

    std::string reason = isConditionTrue ? "" : opposite;
    if (isZero)
      reason += reason.empty() ? "Z = 1" : ", Z = 1";
    cpu.setCurrentOperString("        ", reason + ": NOT perform jump");
  }


  bool isOverflowEqualToSign(const Computer &computer)
  {
    return computer.m_RegO.getNumber() == computer.m_RegS.getNumber();
  }
}


const PerformAssemblerCommand& PerformAssemblerCommand::get(Opcode opcode)
{
  static const std::map<Opcode, std::shared_ptr<const PerformAssemblerCommand>> performers =
  {
    { Opcode::ADD,  std::make_shared<PerformAssemblerCommandADD>() },
    { Opcode::AND,  std::make_shared<PerformAssemblerCommandAND>() },
    { Opcode::CMP,  std::make_shared<PerformAssemblerCommandCMP>() },
    { Opcode::HLT,  std::make_shared<PerformAssemblerCommandHLT>() },
    { Opcode::IN,   std::make_shared<PerformAssemblerCommandIN>() },
    { Opcode::IRET, std::make_shared<PerformAssemblerCommandIRET>() },
    { Opcode::JE,   std::make_shared<PerformAssemblerCommandJE>() },
    { Opcode::JG,   std::make_shared<PerformAssemblerCommandJG>() },
    { Opcode::JL,   std::make_shared<PerformAssemblerCommandJL>() },
    { Opcode::JMP,  std::make_shared<PerformAssemblerCommandJMP>() },
    { Opcode::LDA,  std::make_shared<PerformAssemblerCommandLDA>() },
    { Opcode::LDX,  std::make_shared<PerformAssemblerCommandLDX>() },
    { Opcode::LDSW, std::make_shared<PerformAssemblerCommandLDSW>() },
    { Opcode::OR,   std::make_shared<PerformAssemblerCommandOR>() },
    { Opcode::OUT,  std::make_shared<PerformAssemblerCommandOUT>() },
    { Opcode::SHL,  std::make_shared<PerformAssemblerCommandSHL>() },
    { Opcode::STA,  std::make_shared<PerformAssemblerCommandSTA>() },
    { Opcode::STSW, std::make_shared<PerformAssemblerCommandSTSW>() },
    { Opcode::STX,  std::make_shared<PerformAssemblerCommandSTX>() },
    { Opcode::SUB,  std::make_shared<PerformAssemblerCommandSUB>() }
  };

  return *performers.at(opcode);
}


void PerformAssemblerCommandHLT::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute HLT command");
  cpu.setCurrentOperString("", "HLT command: Stop counter");
  cpu.setHalted(true);
}


void PerformAssemblerCommandIRET::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute IRET command");

  // the address of the next command was saved in cell 256 when the interrupt started
  cpu.set256ToMAR();
  cpu.setM(0);
  cpu.moveDataFromMemToMBR();

  Computer &computer = cpu.getComputer();
  const int address = computer.m_RegMBR.getValue().getAddress();
  cpu.setNumber("Copy value " + std::to_string(address) + " from register 'MBR' (first 15 bits) to register 'PC'",
    { &computer.m_RegMBR }, computer.m_RegPC, address);
}


void PerformAssemblerCommandSHL::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute SHL command");
}


void PerformAssemblerCommandADD::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute ADD command");
}


void PerformAssemblerCommandAND::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute AND command");
}


void PerformAssemblerCommandCMP::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute CMP command");
}


void PerformAssemblerCommandIN::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute IN command");
  cpu.setMAR();
  cpu.moveDataFromIOToMBR();

  Computer &computer = cpu.getComputer();
  const int value = computer.m_RegMBR.getValue().getLowBits(PORT_VALUE_SIZE);
  cpu.setNumber("Copy value " + std::to_string(value) + " (first 8 bits) from register 'MBR' to register 'A'",
    { &computer.m_RegMBR }, computer.m_RegA, value);
}


void PerformAssemblerCommandJE::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.setCurrentOperString("    ", "Execute JE command");

  if (cpu.getComputer().m_RegZ.getNumber() == 1)
    jumpBecause(cpu, command, "Z = 1");
  else
    cpu.setCurrentOperString("        ", "Z = 0: NOT perform jump");
}


void PerformAssemblerCommandJG::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.setCurrentOperString("    ", "Execute JG command");

  jumpAfterComparison(cpu, command, isOverflowEqualToSign(cpu.getComputer()), "O = S", "O is not equal to S");
}


void PerformAssemblerCommandJL::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.setCurrentOperString("    ", "Execute JL command");

  jumpAfterComparison(cpu, command, !isOverflowEqualToSign(cpu.getComputer()), "O is not equal S", "O is equal to S");
}


void PerformAssemblerCommandJMP::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.setCurrentOperString("    ", "Execute JMP command");

  jump(cpu, command);
}


void PerformAssemblerCommandLDA::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute LDA command");
  cpu.setMAR();
  cpu.moveDataFromMemToMBR();

  // copy value from MBR to A
  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'A'",
    computer.m_RegMBR, computer.m_RegA);
}


void PerformAssemblerCommandLDX::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute LDX command");
  cpu.setMAR();
  cpu.moveDataFromMemToMBR();

  // X has 15 bits, as many as the address in a command
  const int value = cpu.getComputer().m_RegMBR.getValue().getAddress();

  cpu.setNumber("Copy value " + std::to_string(value) + " from register 'MBR' (first 15 bits) to register 'X'",
    { &cpu.getComputer().m_RegMBR }, cpu.getComputer().m_RegX, value);
}


void PerformAssemblerCommandLDSW::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute LDSW command");
  cpu.setMAR();
  cpu.moveDataFromMemToMBR();

  Computer &computer = cpu.getComputer();
  const int value = computer.m_RegMBR.getValue().getLowBits(SW_REG_SIZE);
  cpu.setNumber("Copy value " + computer.m_RegMBR.getValueText() + " (first 5 bits) from register 'MBR' to register 'SW'",
    { &computer.m_RegMBR }, computer.m_RegSW, value);

  // the flags are the bits of SW
  int bit = 0;
  for (ComputerLogicBuffer *flag : getFlags(computer))
    cpu.setNumber({ &computer.m_RegSW }, *flag, (value >> bit++) & 1);
}


void PerformAssemblerCommandOR::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute OR command");
}


void PerformAssemblerCommandOUT::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute OUT command");
  cpu.setMAR();

  Computer &computer = cpu.getComputer();
  const int value = computer.m_RegA.getValue().getLowBits(PORT_VALUE_SIZE);
  cpu.setNumber("Copy value " + std::to_string(value) + " (first 8 bits) from register 'A' to register 'MBR'",
    { &computer.m_RegA }, computer.m_RegMBR, value);

  cpu.moveDataFromMBRToIO();
}


void PerformAssemblerCommandSTA::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute STA command");

  cpu.setMAR();

  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegA.getValueText() + " from register 'A' to register 'MBR'",
    computer.m_RegA, computer.m_RegMBR);

  cpu.moveDataFromMBRToMem();
}


void PerformAssemblerCommandSTSW::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute STSW command");
  cpu.setMAR();

  // SW is made of the flags
  Computer &computer = cpu.getComputer();
  const Flags flags = getFlags(computer);
  int value = 0;
  for (int bit = 0; bit < SW_REG_SIZE; bit++)
    value |= flags[bit]->getNumber() << bit;
  cpu.setNumber({ flags.begin(), flags.end() }, computer.m_RegSW, value);

  cpu.copyValue("Copy value " + computer.m_RegSW.getValueText() + " from register 'SW' to register 'MBR'",
    computer.m_RegSW, computer.m_RegMBR);

  cpu.moveDataFromMBRToMem();
}


void PerformAssemblerCommandSTX::performCommand(ControlUnit &cpu, const Word&) const
{
  cpu.setCurrentOperString("    ", "Execute STX command");
  cpu.setMAR();

  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegX.getValueText() + " from register 'X' to register 'MBR'",
    computer.m_RegX, computer.m_RegMBR);

  cpu.moveDataFromMBRToMem();
}


void PerformAssemblerCommandSUB::performCommand(ControlUnit &cpu, const Word &command) const
{
  cpu.performALUCommand(command, "Execute SUB command");
}
