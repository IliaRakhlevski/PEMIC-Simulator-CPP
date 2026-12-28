#include "ProgramRunning.h"
#include <string>
#include <utility>


ProgramRunning::ProgramRunning(Computer &usedComputer, CompiledProgram compiledProgram) :
  computer(usedComputer), cpu(usedComputer), program(std::move(compiledProgram))
{
}


ProgramRunning::~ProgramRunning()
{
  for (ISimulatorObserver *observer : observers)
    computer.getNotifier().removeObserver(*observer);
}


void ProgramRunning::addObserver(ISimulatorObserver &observer)
{
  computer.getNotifier().addObserver(observer);
  observers.push_back(&observer);
}


void ProgramRunning::loadProgToMemory()
{
  computer.resetAll();

  for (const AssemblerLine &line : program.lines)
    computer.m_Memory.setCellValue(line.location, line.content);
}


void ProgramRunning::startProgramRunning()
{
  cpu.setHalted(false);
  cpu.setCurrentOperString("", "Start of running");
  cpu.setCurrentOperString("", "Perform some initializations");

  cpu.setCurrentOperString("    ", "Set start address in register 'PC'");
  cpu.setPC(program.startAddress);

  cpu.setCurrentOperString("    ", "Set Execution and Fetch flags");
  cpu.setE(0);
  cpu.setF(1);
}


void ProgramRunning::continueProgramRunning()
{
  try
  {
    while (true)
    {
      const int address = computer.m_RegPC.getNumber();
      cpu.setCurrentOperString("", "Executing of assembly line at address " + std::to_string(address));
      ControlUnit::checkAddress(address);

      const Word &word = computer.m_Memory.getCell(address).getValue();
      if (!word.isCommand())
      {
        cpu.setCurrentOperString("", word.isEmpty()
          ? "Current assembly line is NULL. End of program running"
          : "Current assembly line is DATA line. End of program running");
        break;
      }

      cpu.moveCommandFromMemToIR();
      cpu.executeAssemblyLine();
      if (cpu.isHalted())
        break;

      // ask for interrupt
      if (!computer.m_RegINT.isAllElementsFalse() && computer.m_RegM.getNumber() == 0)
      {
        cpu.setCurrentOperString("", "Perform an interrupt");
        cpu.performInt();
      }
    }
  }
  catch (const ProgramError &error)
  {
    cpu.setCurrentOperString("", error.what());
  }

  cpu.setCurrentOperString("", "End of running");
}


void ProgramRunning::run()
{
  startProgramRunning();
  continueProgramRunning();
}
