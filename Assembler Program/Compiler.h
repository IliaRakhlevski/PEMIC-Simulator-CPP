#pragma once
#include "PerformAssemblerCommand.h"
#include "AssemblerLine.h"
#include "StringUtils.h"
#include "CompiledProgram.h"
#include <memory>
#include <string>
#include <vector>
using namespace std;


// type of operand (command, parameter of command)
enum _OperType_
{
  OP_TYPE_NUMBER,                        // can be number 
  OP_TYPE_NUMBER_ADDRESS,                // can be both number and address  0 - 32767
  OP_TYPE_NUMBER_ADDRESS_ADDRESSING,     // can be number, address and addressing mode 0 or 1
  OP_TYPE_COMMAND,                       // command
  OP_TYPE_UNKNOWN                        // unknown command
};


// describes operand
typedef struct _Operand_
{
  int    opType;         // type of operand
  string opString;       // string of operand
}Operand;


// One object compiles one text
class Compiler
{
  string error;                // string describes an compilation error
  vector<string> allErrors;    // string contains all the compilation errors
  int startAddress = 0;          // start address of assembly program
  int numLines = 0;              // number of lines in assembly code
  int numErrors = 0;             // number of compilation errors

  unique_ptr<AssemblerLine> compileAssemblerLineWithOneOper(vector<Operand> &opers);
  unique_ptr<AssemblerLine> compileAssemblerLineWithTwoOpers(vector<Operand> &opers);
  unique_ptr<AssemblerLine> compileAssemblerLineWithThreeOpers(vector<Operand> &opers);
  vector<unique_ptr<AssemblerLine>> CompileProgram(string program);


public:
  static int getCommand(string line);
  static shared_ptr<PerformAssemblerCommand> getCommandPerformFunc(int comm);
  unique_ptr<AssemblerLine> compileAssemblerLineWithoutLocation(string line);
  unique_ptr<AssemblerLine> compileAssemblerLineWithLocation(string line); 
  static CompiledProgram getCompiledProgram(string program);
};

