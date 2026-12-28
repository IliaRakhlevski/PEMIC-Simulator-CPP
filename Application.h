#pragma once
#include "ICommand.h"
#include "CommandDispatcher.h"
#include <mutex>
#include "Computer Logic Elements\ComputerLogicElement.h"
#include "Computer Logic Elements\ComputerLogicBuffer.h"
#include "Computer Logic Elements\Computer.h"
#include "Log.h"
#include "Utils.h"
#include "Assembler Program\StringUtils.h"
#include "Computer Logic Elements\Computer.h"
#include "Assembler Program\ProgramRunning.h"
#include <Windows.h>




class Application : public IApplication
{
	static Application *application;   // pointer to the application object
	static std::mutex instance_mutex;  // mutex for singleton
	CommandDispatcher m_CommDisp;	     // command dispetcher object
  HANDLE hThread;

	Application();
	Application(const Application &) = delete;
	Application& operator=(const Application &) = delete;
	
public:

	string program_text;
	CompiledProgram *compiledProgram;
	ProgramRunning *programRunning;

	void LoadProgram(string prog_text);
	void CompileProgram(string prog_text);
	void RunProgram();
  
  void PauseProgram();
  void ResumeProgram();
  void StopProgram();

	uiCallback m_ucb;	// pointer function that sends commands to the WPF GUI

	static Application* instance();

	void setUiCallback(uiCallback ub);

	void CommandReceiver(GUIParam* par);

	~Application();
};

