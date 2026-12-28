#include "CommandDispatcher.h"
#include "Application.h"



/********************************************************************
* Function: CommandReceiver
* Input: GUIParam* par - command parameters
* Output: None
* Description:  receive and dispatch the commands from WPF GUI
********************************************************************/
void CommandDispatcher::CommandReceiver(GUIParam* par)
{
	switch (par->Command)
	{
	case LogicProgramLoad:
	{
		ParamWideString *p_par = (ParamWideString*)(par->Parameters);
		wchar_t *wc = p_par->str;
		std::wstring ws(wc, p_par->size);		
		std::string text(ws.begin(), ws.end());	
		Application::instance()->LoadProgram(text);
		break;
	}
	case LogicProgramCompile:
	{
		ParamWideString *p_par = (ParamWideString*)(par->Parameters);
		wchar_t *wc = p_par->str;
		std::wstring ws(wc, p_par->size);
		std::string text(ws.begin(), ws.end());
		Application::instance()->CompileProgram(text);
		break;
	}
	case LogicProgramRun:
	{
		Application::instance()->RunProgram();
		break;
	}
  case LogicProgramStop:
  {
    Application::instance()->StopProgram();
    break;
  }
  case LogicProgramPause:
  {
    Application::instance()->PauseProgram();
    break;
  }
  case LogicProgramResume:
  {
    Application::instance()->ResumeProgram();
    break;
  }
	default:
		break;
	};
}

CommandDispatcher::CommandDispatcher()
{
}


CommandDispatcher::~CommandDispatcher()
{
}
