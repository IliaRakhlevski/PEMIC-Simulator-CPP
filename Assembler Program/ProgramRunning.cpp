#include "ProgramRunning.h"



ProgramRunning::ProgramRunning(CompiledProgram *_compiledProgram) : compiledProgram(_compiledProgram)
{
  PerformAssemblerCommand::currentCommand = nullptr;
  EndAddress = 0;
  progRunning = false;
}


ProgramRunning::~ProgramRunning()
{
  for (ISimulatorObserver *observer : observers)
    Computer::instance()->getNotifier().removeObserver(*observer);

  PerformAssemblerCommand::currentCommand = nullptr;
  delete compiledProgram;
  EndAddress = 0;
  progRunning = false;

}

void ProgramRunning::add_observer(ISimulatorObserver &observer)
{
  Computer::instance()->getNotifier().addObserver(observer);
  observers.push_back(&observer);
}


void ProgramRunning::LoadProgToMemory()
{
  if (compiledProgram == nullptr)
    return;

  Computer *comp = Computer::instance();

  comp->resetAll();

  for (auto line : compiledProgram->compiledProgram)
  {
    int location = line->getLineLocation();
    int lineType = line->getLineType();
    Assembler *assembler = line->getAssembler()->getValue();
    comp->m_Memory->setCellValue(location, assembler, lineType);
  }
}


void ProgramRunning::StartProgramRunning()
{

 /* if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetCurrentOperString("", "Start of running");

 /* if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetCurrentOperString("", "Perform some initializations");

  /*if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetCurrentOperString("    ", "Set start address in register 'PC'");

  /*if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetPC(compiledProgram->startAddress);

 /* if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetCurrentOperString("    ", "Set Execution and Fetch flags");

  /*if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetE(0);

 /* if (!progRunning)
    return;*/

  PerformAssemblerCommand::SetF(1);

}


void ProgramRunning::ContinueProgramRunning()
{

  while (progRunning)
  {
    string c;
	  c = "Executing of assembly line at address " + to_string(((AssemblerData *)Computer::instance()->m_RegPC->getValue())->getNumber());
    PerformAssemblerCommand::SetCurrentOperString("", c);

   /* if (!progRunning)
      break;*/

    AssemblerData *pc_data = dynamic_cast<AssemblerData*>(Computer::instance()->m_RegPC->getValue());
    Assembler *ass_comm = Computer::instance()->m_Memory->getCellValue(static_cast<size_t>(pc_data->getNumber()));

    if (ass_comm == nullptr)
    {
      PerformAssemblerCommand::SetCurrentOperString("", "Current assembly line is NULL. End of program running");
      break;
    }
    else if (ass_comm->getType() == ASSEMBER_DATA)
    {
      PerformAssemblerCommand::SetCurrentOperString("", "Current assembly line is DATA line. End of program running");
      break;
    }

    PerformAssemblerCommand::currentCommand = dynamic_cast<AssemblerCommand*>(ass_comm);

    PerformAssemblerCommand::MoveCommandFromMemToIR();

    /*if (!progRunning)
      break;*/

    PerformAssemblerCommand::ExecuteAssemblyLine();

    /*if (!progRunning)
      break;*/

    // ask for interrupt
    if (!Computer::instance()->m_RegINT->isAllElementsFalse() && ((AssemblerData*)Computer::instance()->m_RegM->getValue())->getNumber() == 0)
    {
      PerformAssemblerCommand::SetCurrentOperString("", "Perform an interrupt");

     /* if (!progRunning)
        break;*/

      PerformAssemblerCommand::PerformInt();

     /* if (!progRunning)
        break;*/
    }

    if (EndAddress == ((AssemblerData*)Computer::instance()->m_RegPC->getValue())->getNumber())
    {
      PerformAssemblerCommand::SetCurrentOperString("", "Current assembly line is last address of running. End of program running");
      break;
    }
	
  }

  PerformAssemblerCommand::SetCurrentOperString("", "End of running");
}


void ProgramRunning::Run()
{
  progRunning = true;
  StartProgramRunning();
 /* if (!progRunning)
    return;*/
  ContinueProgramRunning();
}
