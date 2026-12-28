#include "Log.h"


char* Log::m_LogMessageTypeNameArray[] =
{
  "MESSAGE",
  "WARNING",
  "ERROR",
  "UNKNOWN"
};

int Log::m_LogMessageTypeNameArrayLen = sizeof(Log::m_LogMessageTypeNameArray) /
sizeof(Log::m_LogMessageTypeNameArray[0]);


char* Log::getLogMessageTypeNameArray(int index)
{
  if (index < 0 || index > m_LogMessageTypeNameArrayLen - 1)
    return m_LogMessageTypeNameArray[m_LogMessageTypeNameArrayLen - 1];
  return m_LogMessageTypeNameArray[index];
}


void Log::writeToLog(int type, string strValue)
{
  ofstream output("Log.txt", ios::out | ios::app);
  output << getLogMessageTypeNameArray(type) << ": " << strValue << endl;
}


void Log::writeToLog(string strValue)
{
	ofstream output("Log.txt", ios::out | ios::app);
	output << strValue << endl;
}


void Log::writeToLogWithElementName(int type, string strValue, string name)
{
  char c_str[200];
  sprintf_s(c_str, "%s. Element ID: %s", strValue.c_str(), name.c_str());
  Log::writeToLog(type, string(c_str));
}


void Log::initLog()
{
  ofstream output("Log.txt", ios::out | ios::trunc);
}

Log::Log()
{
}


Log::~Log()
{
}
