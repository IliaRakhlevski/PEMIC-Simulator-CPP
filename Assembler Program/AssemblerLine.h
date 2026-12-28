#pragma once
#include "PerformAssemblerCommand.h"
#include "../Log.h"
#include <memory>
#include <string>
using namespace std;


enum _TypeOfAssemblerLine_
{
  ASSEMBER_UNKNOWN,   // unknown line
  ASSEMBER_COMMAND,   // command line
  ASSEMBER_DATA       // data line (some number)  
};


enum _AssemblerCommand_
{
  ADD,
  AND,
  CMP,
  HLT,
  IN,
  IRET,
  JE,
  JG,
  JL,
  JMP,
  LDA,
  LDX,
  LDSW,
  OR,
  OUT,
  SHL,
  STA,
  STSW,
  STX,
  SUB,
  UNK   // unknown command 
};


// addressing description
enum Addressing
{
  DIRECT_ADDRESSING,    // direct addressing
  INDIRECT_ADDRESSING   // indirect addressing
};


class Assembler
{
  int type;                             // type of the assembler line
  string commandString;                 // command string
  int commandType = 0;                  // command type

public:

  Assembler(int _type) : type(_type) {}
  int getType() const;
  virtual unique_ptr<Assembler> copyValue() const = 0;
  virtual string toString() const { return commandString; }   // the text of a command, the digits of a number
  virtual ~Assembler() = default;
  void setCommandString(string command) { commandString = command; }
  string getCommandString() { return commandString; }
  void setCommandType(int _commandType) { commandType = _commandType; }
  int getCommandType() { return commandType; }
};


class AssemblerCommand : public Assembler
{
  int assemblerCommand;                           // type of assembler command
  int addressingParam;                            // first (optional) parameter
  size_t addressParam;                            // second parameter - address
  shared_ptr<PerformAssemblerCommand> performCommand;   // executes the command, common to all LDA, all ADD...

public:

  AssemblerCommand(int command, int addressing, size_t address, shared_ptr<PerformAssemblerCommand> perform);
  int getAssemblerCommand() const;
  int getAddressingParam() const;
  size_t getAddressParam() const;
  unique_ptr<Assembler> copyValue() const override;
  void PerformCommand(ControlUnit &cpu);
};


class AssemblerData : public Assembler
{
   int numberData;         // data - some signed number, described by 24 bits

public:

  AssemblerData(int number);
  int getNumber() const;
  string toString() const override { return to_string(numberData); }
  unique_ptr<Assembler> copyValue() const override;
};


class AssemblerLine
{
  size_t lineLocation;            // location (address) of the command (data) in memory, if it is found there
  unique_ptr<Assembler> assemblerParam;

public:

  AssemblerLine(size_t location, unique_ptr<Assembler> assembler);
  size_t getLineLocation() const;
  void setLineLocation(size_t location);
  int getLineType() { return assemblerParam->getType(); }
  Assembler* getAssembler() { return assemblerParam.get(); }
};

