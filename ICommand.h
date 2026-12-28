#pragma once

#include "CommandInfo.h"

// callback, pointer to function that sending command to WPF
typedef void(*uiCallback)(const GUIParam* info);

// Exported interface
class __declspec(dllexport) IApplication {
public:
	virtual void CommandReceiver(GUIParam* par) = 0;
};

// Exported methods
// Creates an IApplication given a callback function from the PInvoke client
extern "C" __declspec(dllexport) IApplication* CreateApplication(uiCallback);
// signals the Application object to start sending datas
extern "C" __declspec(dllexport) void Send(IApplication*, void* par);
// Destroys the Application object
extern "C" __declspec(dllexport) void DestroyApplication(IApplication*);