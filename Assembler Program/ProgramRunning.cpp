#include "ProgramRunning.h"



ProgramRunning::ProgramRunning(Computer &_computer, CompiledProgram _compiledProgram) :
  computer(_computer), cpu(_computer), compiledProgram(std::move(_compiledProgram))
{
  EndAddress = 0;
  progRunning = false;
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
    int lineType = line->getLineType();
    Assembler *assembler = line->getAssembler();
    computer.m_Memory.setCellValue(location, assembler, lineType);
  }
}


void ProgramRunning::StartProgramRunning()
{

 /* if (!progRunning)
    return;*/

  cpu.SetCurrentOperString("", "Start of running");

 /* if (!progRunning)
    return;*/

  cpu.SetCurrentOperString("", "Perform some initializations");

  /*if (!progRunning)
    return;*/

  cpu.SetCurrentOperString("    ", "Set start address in register 'PC'");

  /*if (!progRunning)
    return;*/

  cpu.SetPC(compiledProgram.startAddress);

 /* if (!progRunning)
    return;*/

  cpu.SetCurrentOperString("    ", "Set Execution and Fetch flags");

  /*if (!progRunning)
    return;*/

  cpu.SetE(0);

 /* if (!progRunning)
    return;*/

  cpu.SetF(1);

}


void ProgramRunning::ContinueProgramRunning()
{
  try
  {
    while (progRunning)
    {
      string c;
  	  c = "Executing of assembly line at address " + to_string(((AssemblerData *)computer.m_RegPC.getValue())->getNumber());
      cpu.SetCurrentOperString("", c);

     /* if (!progRunning)
        break;*/

      AssemblerData *pc_data = dynamic_cast<AssemblerData*>(computer.m_RegPC.getValue());
      ControlUnit::CheckAddress(pc_data->getNumber());
      Assembler *ass_comm = computer.m_Memory.getCellValue(static_cast<size_t>(pc_data->getNumber()));

      if (ass_comm == nullptr)
      {
        cpu.SetCurrentOperString("", "Current assembly line is NULL. End of program running");
        break;
      }
      else if (ass_comm->getType() == ASSEMBER_DATA)
      {
        cpu.SetCurrentOperString("", "Current assembly line is DATA line. End of program running");
        break;
      }

      cpu.MoveCommandFromMemToIR();

      /*if (!progRunning)
        break;*/

      cpu.ExecuteAssemblyLine();

      /*if (!progRunning)
        break;*/

      // ask for interrupt
      if (!computer.m_RegINT.isAllElementsFalse() && ((AssemblerData*)computer.m_RegM.getValue())->getNumber() == 0)
      {
        cpu.SetCurrentOperString("", "Perform an interrupt");

       /* if (!progRunning)
          break;*/

        cpu.PerformInt();

       /* if (!progRunning)
          break;*/
      }

      if (EndAddress == ((AssemblerData*)computer.m_RegPC.getValue())->getNumber())
      {
        cpu.SetCurrentOperString("", "Current assembly line is last address of running. End of program running");
        break;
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
  progRunning = true;
  StartProgramRunning();
 /* if (!progRunning)
    return;*/
  ContinueProgramRunning();
}
