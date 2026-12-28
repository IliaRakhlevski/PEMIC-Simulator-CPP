#include "ProgramRunning.h"



ProgramRunning::ProgramRunning(CompiledProgram *_compiledProgram = nullptr) : compiledProgram(_compiledProgram)
{
  PerformAssemblerCommand::currentOperString.registerObserver(NotificationsDispatcher::instance());
  PerformAssemblerCommand::currentCommand = nullptr;
  EndAddress = 0;
  progRunning = false;
}


ProgramRunning::~ProgramRunning()
{
  PerformAssemblerCommand::currentOperString.removeObserver(NotificationsDispatcher::instance());
  PerformAssemblerCommand::currentCommand = nullptr;
  delete compiledProgram;
  EndAddress = 0;
  progRunning = false;

}

void ProgramRunning::LoadProgToMemory()
{
  if (compiledProgram == nullptr)
    return;

  Computer *comp = Computer::instance();

  comp->resetAll();

  for each(auto line in compiledProgram->compiledProgram)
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
    char c[100];
	  sprintf_s(c, "Executing of assembly line at address %d", ((AssemblerData *)Computer::instance()->m_RegPC->getValue(false))->getNumber());
    PerformAssemblerCommand::SetCurrentOperString("", c);

   /* if (!progRunning)
      break;*/

    AssemblerData *pc_data = dynamic_cast<AssemblerData*>(Computer::instance()->m_RegPC->getValue(false));
    Assembler *ass_comm = Computer::instance()->m_Memory->getCellValue(static_cast<size_t>(pc_data->getNumber()), false);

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

    if (EndAddress == ((AssemblerData*)Computer::instance()->m_RegPC->getValue(false))->getNumber())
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
