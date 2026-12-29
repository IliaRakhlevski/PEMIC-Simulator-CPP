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
  state = &RunState::stopped();
  computer.resetAll();

  for (const AssemblerLine &line : program.lines)
    computer.m_Memory.setCellValue(line.location, line.content);
}


void ProgramRunning::begin()
{
  cpu.setCurrentOperString("", "Start of running");
  cpu.setCurrentOperString("", "Perform some initializations");

  cpu.setCurrentOperString("    ", "Set start address in register 'PC'");
  cpu.setPC(program.startAddress);

  cpu.setCurrentOperString("    ", "Set Execution and Fetch flags");
  cpu.reset();
}


void ProgramRunning::end()
{
  state = &RunState::stopped();
  cpu.setCurrentOperString("", "End of running");
}


bool ProgramRunning::beginCycle()
{
  if (cpu.getCycle() == Cycle::INTERRUPT)
    cpu.setCurrentOperString("", "Perform an interrupt");

  if (cpu.getCycle() != Cycle::FETCH)
    return true;

  const int address = computer.m_RegPC.getNumber();
  cpu.setCurrentOperString("", "Executing of assembly line at address " + std::to_string(address));
  ControlUnit::checkAddress(address);

  const Word &word = computer.m_Memory.getCell(address).getValue();
  if (word.isCommand())
    return true;

  cpu.setCurrentOperString("", word.isEmpty()
    ? "Current assembly line is NULL. End of program running"
    : "Current assembly line is DATA line. End of program running");
  return false;
}


void ProgramRunning::performTick()
{
  try
  {
    if (cpu.getCounter() == 0 && !beginCycle())
    {
      end();
      return;
    }

    cpu.tick();
    if (cpu.isHalted())
      end();
  }
  catch (const ProgramError &error)
  {
    cpu.setCurrentOperString("", error.what());
    end();
  }
}


void ProgramRunning::performStep()
{
  do
    performTick();
  while (!isStopped() && (cpu.getCounter() != 0 || cpu.getCycle() == Cycle::EXECUTE));
}


ProgramRunning::Memento ProgramRunning::createMemento()
{
  Memento memento;
  memento.computer = computer.getState();
  memento.cpu = cpu.getState();
  memento.state = state;
  computer.m_Memory.startRecording();
  return memento;
}


void ProgramRunning::completeMemento(Memento &memento)
{
  // Added, not replaced: after going back this memento is the last one again and is completed again
  const std::vector<CellChange> changes = computer.m_Memory.takeChanges();
  memento.cellChanges.insert(memento.cellChanges.end(), changes.begin(), changes.end());
}


void ProgramRunning::restore(const Memento &memento)
{
  computer.m_Memory.undo(memento.cellChanges);
  computer.setState(memento.computer);
  cpu.setState(memento.cpu);
  state = memento.state;
}


void ProgramRunning::run()
{
  start();
  while (isRunning())
    tick();
}
