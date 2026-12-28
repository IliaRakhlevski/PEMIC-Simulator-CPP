#include "NotificationsDispatcher.h"
#include "..\Application.h"

NotificationsDispatcher* NotificationsDispatcher::m_Instance = 0;


NotificationsDispatcher::NotificationsDispatcher()
{
}


NotificationsDispatcher::~NotificationsDispatcher()
{
}



void NotificationsDispatcher::NotificationsProcess(ObserverParams *params)
{
	if (params->type == BUFFER_VALUE)
	{
		ObserverParamsBufferChanges *par = dynamic_cast<ObserverParamsBufferChanges*>(params);
		ComputerLogicBuffer* elem = (ComputerLogicBuffer*)(par->element);

		if (elem->getElementType() == MEM_CELL || elem->getElementType() == REGISTER || elem->getElementType() == BUS)
		{
		//	if (elem->getElementType() == REGISTER && elem->getValue(false)->getType() == ASSEMBER_DATA)
		//	if ((elem->getElementType() == REGISTER || elem->getElementType() == BUS) && elem->getValue(false)->getType() == ASSEMBER_DATA)
			if (elem->getValue(false)->getType() == ASSEMBER_DATA)
			{
				if (elem->getElementID() == ALU_REG_A || elem->getElementID() == ALU_REG_MBR || elem->getElementID() == ALU_REG_RES)
				{
					Data *data = new Data(DATA_REG_SIZE, false);
					data->SetNumber((int)((AssemblerData*)elem->getValue(false))->getNumber());
					data->GetBitsFromNumber();
					data->ConvertToString();
					string bits = data->getBitsString();
					((AssemblerData*)elem->getValue(false))->setCommandString(bits);
				}
				else
				{
					int num = ((AssemblerData*)elem->getValue(false))->getNumber();
					((AssemblerData*)elem->getValue(false))->setCommandString(std::to_string(num));
				}
			}
			string s = elem->getValue(false)->getCommandString();
			ParamString *s_par = new ParamString();
			s_par->size = s.length();
			s_par->elemID = elem->getElementID();
			s_par->str = const_cast<char*>(s.c_str());

			GUIParam *params = new GUIParam();

			if (par->action == SET_VALUE || par->action == CLEAR_VALUE)
			{
				if (elem->getElementType() == MEM_CELL)
					params->Command = GuiSetMemoryValue;
				else
					params->Command = GuiSetRegisterValue;
			}
			else if (par->action == GET_VALUE)
			{
				if (elem->getElementType() == MEM_CELL)
					params->Command = GuiGetMemoryValue;
				else
					params->Command = GuiGetRegisterValue;
			}

			params->Parameters = s_par;

			Application::instance()->m_ucb(params);

			delete s_par;
			delete params;
		}

	}
	else if (params->type == CURRENT_OPER_STRING)
	{
		ObserverParamsCurrentString *par = dynamic_cast<ObserverParamsCurrentString*>(params);
		cout << "Notification, current operation: " << par->currentOperString << endl;

		ParamString *s_par = new ParamString();
		s_par->size = par->currentOperString.length();
		s_par->elemID = -1;
		s_par->str = const_cast<char*>(par->currentOperString.c_str());

		GUIParam *params = new GUIParam();
		params->Command = GuiSetOperationString;
		params->Parameters = s_par;

		Application::instance()->m_ucb(params);

		delete s_par;
		delete params;
	}

	delete params;
}
