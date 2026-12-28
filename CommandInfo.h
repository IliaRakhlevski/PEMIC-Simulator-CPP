#pragma once
#include <stdint.h>
#include <string>


/******** Logic commands  *****************/
enum LogicCommand
{
	LogicProgramRun = 0,
	LogicProgramLoad = 1,
	LogicProgramCompile = 2,
  LogicProgramStop = 3,
  LogicProgramPause = 4,
  LogicProgramResume = 5

};


/******** GUI commands  *****************/
enum GUICommand
{
	GuiSetMemoryValue = 0,
	GuiSetRegisterValue = 1,
	GuiSetOperationString = 2,
	GuiGetRegisterValue = 3,
	GuiGetMemoryValue = 4,
	GuiCompileErrors = 5
};


/************ Parameters *****************/
struct GUIParam
{	
	int Command;			  // command id
	void* Parameters;		// parameters
};


struct ParamWideString
{
	int size;
	wchar_t *str;

};


struct ParamString
{
  int elemID;
  int size;
  char *str;
};



struct ParamInteger
{
	int ParamInt;
	ParamInteger(int value) : ParamInt(value) {}
};