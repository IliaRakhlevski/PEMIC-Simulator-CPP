#pragma once
#include <string>
#include <vector>
#include "../ALU Operations/DataOperation.h"


class AssemblerCommand;
class ComputerLogicBuffer;
class ComputerLogicElement;


class PerformAssemblerCommand
{
public:

  static AssemblerCommand *currentCommand;

  static void SetCurrentOperString(string spaces, string main_string);

  // elements a value comes from; empty for a constant
  typedef vector<const ComputerLogicElement*> Elements;

  static void AnnounceTransfer(const string &text, const Elements &from, const ComputerLogicElement &to);
  static void CopyValue(const string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to);
  static void SetNumber(const string &text, const Elements &from, ComputerLogicBuffer &to, int number);

  static void SetPC(int val, const Elements &from = {});
  static void SetE(int val);
  static void SetF(int val);
  static void SetS(int val);
  static void SetZ(int val);
  static void SetO(int val);
  static void SetM(int val);
  static void SetC(int val);

  static void SetMAR();
  static void MoveCommandFromMemToIR();
  static void SetRWandAddressBus(int value);
  static void ExecuteAssemblyLine();
  static void PerformInt();
  static void Set256ToMAR();
  static void MoveDataFromMBRToMem();
  static void MoveDataFromMemToMBR();
  static void MoveDataFromMBRToAluMBR();
  static void MoveDataFromAToAluA();
  static void MoveDataFromAluResToA();
  static void PerformALUCommand(AssemblerCommand *command, string mes);
  static void PerformALUOperation(AssemblerCommand *command);

  PerformAssemblerCommand();
  virtual void PerformCommand(AssemblerCommand *command);
  virtual ~PerformAssemblerCommand() {};
  virtual PerformAssemblerCommand* getCopy() { return nullptr; }
};

class PerformAssemblerCommandHLT : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandHLT; }
};


class PerformAssemblerCommandIRET : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandIRET; }
};


class PerformAssemblerCommandSHL : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandSHL; }
};

class PerformAssemblerCommandADD : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandADD; }
};


class PerformAssemblerCommandAND : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandAND; }
};


class PerformAssemblerCommandCMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandCMP; }
};


class PerformAssemblerCommandIN : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandIN; }
};

class PerformAssemblerCommandJE : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandJE; }
};

class PerformAssemblerCommandJG : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandJG; }
};

class PerformAssemblerCommandJL : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandJL; }
};

class PerformAssemblerCommandJMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandJMP; }
};

class PerformAssemblerCommandLDA : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandLDA; }
};

class PerformAssemblerCommandLDX : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandLDX; }
};

class PerformAssemblerCommandLDSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandLDSW; }
};

class PerformAssemblerCommandOR : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandOR; }
};

class PerformAssemblerCommandOUT : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandOUT; }
};

class PerformAssemblerCommandSTA : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandSTA; }
};

class PerformAssemblerCommandSTSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandSTSW; }
};

class PerformAssemblerCommandSTX : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandSTX; }
};

class PerformAssemblerCommandSUB : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command);
  PerformAssemblerCommand* getCopy() { return new PerformAssemblerCommandSUB; }
};