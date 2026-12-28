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

  static AssemblerCommand *currentCommand;   // the command in IR, not owned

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
  virtual ~PerformAssemblerCommand() = default;
};

class PerformAssemblerCommandHLT : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};


class PerformAssemblerCommandIRET : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};


class PerformAssemblerCommandSHL : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandADD : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};


class PerformAssemblerCommandAND : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};


class PerformAssemblerCommandCMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};


class PerformAssemblerCommandIN : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandJE : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandJG : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandJL : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandJMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandLDA : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandLDX : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandLDSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandOR : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandOUT : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandSTA : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandSTSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandSTX : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};

class PerformAssemblerCommandSUB : public PerformAssemblerCommand
{
public:
  void PerformCommand(AssemblerCommand *command) override;
};
