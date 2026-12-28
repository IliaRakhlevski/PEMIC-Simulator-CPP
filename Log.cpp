#include "Log.h"


const char* Log::m_LogMessageTypeNameArray[] =
{
  "MESSAGE",
  "WARNING",
  "ERROR",
  "UNKNOWN"
};

int Log::m_LogMessageTypeNameArrayLen = sizeof(Log::m_LogMessageTypeNameArray) /
sizeof(Log::m_LogMessageTypeNameArray[0]);


const char* Log::getLogMessageTypeNameArray(int index)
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
  string c_str;
  c_str = strValue + ". Element ID: " + name;
  Log::writeToLog(type, c_str);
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
