#pragma once
#include "PerformAssemblerCommand.h"
#include "../Log.h"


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
  int commandType;                      // command type

public:

  Assembler(int _type) : type(_type) {}
  Assembler(const Assembler& obj) : type(obj.type), commandString(obj.commandString), commandType(obj.commandType) {};
  int getType() const;
  virtual Assembler* getValue() { return nullptr; }
  virtual Assembler* copyValue() { return nullptr; }
  virtual string toString() const { return commandString; }   // the text of a command, the digits of a number
  virtual ~Assembler() {}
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
  PerformAssemblerCommand *performCommand;        // object that executes the command
  

public:

  AssemblerCommand(int command, int addressing, size_t address, PerformAssemblerCommand *perform);
  AssemblerCommand(const AssemblerCommand& obj);
  AssemblerCommand& operator=(const AssemblerCommand& obj);
  int getAssemblerCommand() const;
  int getAddressingParam() const;
  size_t getAddressParam() const;
  Assembler* getValue();
  Assembler* copyValue();
  void PerformCommand();
  virtual ~AssemblerCommand();
};


class AssemblerData : public Assembler
{
   int numberData;         // data - some signed number, described by 24 bits

public:

  AssemblerData(int number);
  AssemblerData(const AssemblerData& obj);
  AssemblerData& operator=(const AssemblerData& obj);
  int getNumber() const;
  string toString() const override { return to_string(numberData); }
  Assembler* getValue();
  Assembler* copyValue();
  virtual ~AssemblerData() {}
};


class AssemblerLine
{
  size_t lineLocation;            // location (address) of the command (data) in memory, if it is found there
  Assembler* assemblerParam;

public:

  AssemblerLine(size_t location, Assembler* assembler);
  AssemblerLine(const AssemblerLine& obj);
  AssemblerLine& operator=(const AssemblerLine& obj);
  size_t getLineLocation() const;
  void setLineLocation(size_t location);
  int getLineType() { return assemblerParam->getType(); }
  Assembler* getAssembler() { return assemblerParam; }
  virtual ~AssemblerLine();
};

