#pragma once
#include "ICommand.h"
#include "CommandInfo.h"
//#include "Application.h"



// class CommandDispatcher is used to receive and dispatch the commands,
// received from WPF
class CommandDispatcher
{


public:

	CommandDispatcher();
	~CommandDispatcher();

	void CommandReceiver(GUIParam* par);
};

