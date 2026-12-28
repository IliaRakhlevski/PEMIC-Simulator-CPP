#pragma once
#include <iostream>
#include <fstream>
#include <string>
using namespace std;


enum
{
  MESSAGE,
  WARNING,
  ERROR
};


class Log
{

  static char* m_LogMessageTypeNameArray[];
  static int m_LogMessageTypeNameArrayLen;

  static char* getLogMessageTypeNameArray(int index);

public:

  static void initLog();
  static void writeToLog(int type, string strValue);
  static void writeToLog(string strValue);
  static void writeToLogWithElementName(int type, string strValue, string name);

  Log();
  ~Log();
};

