#include "ProgramRunning.h"



ProgramRunning::ProgramRunning(Computer &_computer, CompiledProgram _compiledProgram) :
  computer(_computer), cpu(_computer), compiledProgram(std::move(_compiledProgram))
{
}


ProgramRunning::~ProgramRunning()
{
  for (ISimulatorObserver *observer : observers)
    computer.getNotifier().removeObserver(*observer);
}


void ProgramRunning::add_observer(ISimulatorObserver &observer)
{
  computer.getNotifier().addObserver(observer);
  observers.push_back(&observer);
}


void ProgramRunning::LoadProgToMemory()
{
  computer.resetAll();

  for (const auto &line : compiledProgram.compiledProgram)
  {
    int location = line->getLineLocation();
    Assembler *assembler = line->getAssembler();
    computer.m_Memory.setCellValue(location, assembler);
  }
}


void ProgramRunning::StartProgramRunning()
{

  cpu.SetCurrentOperString("", "Start of running");

  cpu.SetCurrentOperString("", "Perform some initializations");

  cpu.SetCurrentOperString("    ", "Set start address in register 'PC'");

  cpu.SetPC(compiledProgram.startAddress);

  cpu.SetCurrentOperString("    ", "Set Execution and Fetch flags");

  cpu.SetE(0);

  cpu.SetF(1);

}


void ProgramRunning::ContinueProgramRunning()
{
  try
  {
    while (true)
    {
      string c;
  	  c = "Executing of assembly line at address " + to_string(((AssemblerData *)computer.m_RegPC.getValue())->getNumber());
      cpu.SetCurrentOperString("", c);


      AssemblerData *pc_data = dynamic_cast<AssemblerData*>(computer.m_RegPC.getValue());
      ControlUnit::CheckAddress(pc_data->getNumber());
      Assembler *ass_comm = computer.m_Memory.getCellValue(static_cast<size_t>(pc_data->getNumber()));

      if (ass_comm->getType() == ASSEMBER_DATA)
      {
        cpu.SetCurrentOperString("", "Current assembly line is DATA line. End of program running");
        break;
      }

      cpu.MoveCommandFromMemToIR();

      cpu.ExecuteAssemblyLine();

      // ask for interrupt
      if (!computer.m_RegINT.isAllElementsFalse() && ((AssemblerData*)computer.m_RegM.getValue())->getNumber() == 0)
      {
        cpu.SetCurrentOperString("", "Perform an interrupt");

        cpu.PerformInt();

      }
    }
  }
  catch (const ProgramError &error)
  {
    cpu.SetCurrentOperString("", error.what());
  }

  cpu.SetCurrentOperString("", "End of running");
}


void ProgramRunning::Run()
{
  StartProgramRunning();
  ContinueProgramRunning();
}
