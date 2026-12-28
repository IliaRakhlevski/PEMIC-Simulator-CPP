#include "NotificationsDispatcher.h"

NotificationsDispatcher* NotificationsDispatcher::m_Instance = 0;


NotificationsDispatcher::NotificationsDispatcher()
{
}


NotificationsDispatcher::~NotificationsDispatcher()
{
}



void NotificationsDispatcher::NotificationsProcess(ObserverParams *params)
{
	// the console prints the operation messages only; changes of registers,
	// buses and memory (BUFFER_VALUE) are sent too, for a future GUI
	if (params->type == CURRENT_OPER_STRING)
	{
		ObserverParamsCurrentString *par = dynamic_cast<ObserverParamsCurrentString*>(params);
		cout << "Notification, current operation: " << par->currentOperString << endl;
	}

	delete params;
}
