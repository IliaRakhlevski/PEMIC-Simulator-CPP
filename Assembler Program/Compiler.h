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


class Compiler
{
  static string error;              // string describes an compilation error
  static vector<string> allErrors;  // string contains all the compilation errors
  static int startAddress;          // start address of assembly program
  static int numLines;              // number of lines in assembly code
  static int numErrors;             // number of compilation errors

  static unique_ptr<AssemblerLine> compileAssemblerLineWithOneOper(vector<Operand> &opers);
  static unique_ptr<AssemblerLine> compileAssemblerLineWithTwoOpers(vector<Operand> &opers);
  static unique_ptr<AssemblerLine> compileAssemblerLineWithThreeOpers(vector<Operand> &opers);
  static vector<unique_ptr<AssemblerLine>> CompileProgram(string program);


public:
  Compiler();
  static int getCommand(string line);
  static shared_ptr<PerformAssemblerCommand> getCommandPerformFunc(int comm);
  static unique_ptr<AssemblerLine> compileAssemblerLineWithoutLocation(string line);
  static unique_ptr<AssemblerLine> compileAssemblerLineWithLocation(string line); 
  static CompiledProgram getCompiledProgram(string program);
  virtual ~Compiler();
};

