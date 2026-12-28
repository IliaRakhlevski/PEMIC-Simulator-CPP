#include "Application.h"
#include <thread>


Application* Application::application = nullptr;
std::mutex Application::instance_mutex;


IApplication* CreateApplication(uiCallback ub)
{
	// create the DLL application
	Application* app = Application::instance();
	// set UI callback function (to send commands from DLL to WPF)
	app->setUiCallback(ub);	

	return app;
}


void Send(IApplication* im, void* par)
{
	GUIParam *gui_par = (GUIParam *)par;
	im->CommandReceiver(gui_par);
}


void DestroyApplication(IApplication* im)
{	
	// delete the DLL application
	delete im;
}


void Application::CommandReceiver(GUIParam* par)
{
	m_CommDisp.CommandReceiver(par);
}


Application* Application::instance()
{
	if (application == nullptr)
	{
		std::lock_guard<std::mutex> mlock(instance_mutex);
		if (application == nullptr)
		{
			Application* temp = new Application;
			application = temp;
		}
	}
	return application;
}



void Application::setUiCallback(uiCallback ub)
{
	m_ucb = ub;
}


void Application::CompileProgram(string prog_text)
{
	string errors_str = "";
	CompiledProgram *compiledProg = Compiler::getCompiledProgram(prog_text);
	for each(string str in compiledProg->Errors)
	{
		errors_str += str;
	}

	ParamString *s_par = new ParamString();
	s_par->size = errors_str.length();
	s_par->elemID = -1;
	s_par->str = const_cast<char*>(errors_str.c_str());

	GUIParam *params = new GUIParam();
	params->Command = GuiCompileErrors;
	params->Parameters = s_par;

	Application::instance()->m_ucb(params);

	delete s_par;
	delete params;
	
}


void Application::LoadProgram(string prog_text)
{
	program_text = prog_text;  
	compiledProgram = Compiler::getCompiledProgram(program_text);
	programRunning = new ProgramRunning(compiledProgram);
	programRunning->LoadProgToMemory();
}


DWORD WINAPI Run(CONST LPVOID lpParam)
{
  Application::instance()->programRunning->Run();
  return 0;
}


void Application::RunProgram()
{
	if (programRunning != nullptr)
	{
	//	thread t(&ProgramRunning::Run, programRunning);
	//	t.detach();
    hThread = CreateThread(NULL, 0, &Run, NULL, 0, NULL);
    if (NULL == hThread) {
      exit(1);
    }
	}
}


void Application::PauseProgram()
{
  SuspendThread(hThread);
}


void Application::ResumeProgram()
{
  ResumeThread(hThread);
}


void Application::StopProgram()
{
//  programRunning->setProgRunning(false);
  SuspendThread(hThread);
  Sleep(100);
  delete programRunning;
  Sleep(200);
  TerminateThread(hThread, 0);
  Sleep(500);
  CloseHandle(hThread);
//  delete programRunning;
}


Application::Application()
{
//	Log::initLog();

	Computer::instance();
}


Application::~Application()
{
	delete compiledProgram;
	delete programRunning;
}
