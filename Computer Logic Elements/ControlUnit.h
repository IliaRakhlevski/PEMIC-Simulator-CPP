#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include "../Assembler Program/AssemblerLine.h"


class Computer;
class ComputerLogicBuffer;
class ComputerLogicElement;


// The program did something the computer cannot do, so its run ends
class ProgramError : public std::runtime_error
{
public:
  using std::runtime_error::runtime_error;
};


// The control unit of one computer: fetches the command at PC into IR and
// executes it. Its functions are the micro-operations the commands are made of.
class ControlUnit
{
  Computer &computer;

public:

  explicit ControlUnit(Computer &_computer);

  Computer& getComputer() { return computer; }

  // the command in IR, which remains the owner
  AssemblerCommand* getCurrentCommand() const;

  void SetCurrentOperString(string spaces, string main_string);

  // elements a value comes from; empty for a constant
  typedef vector<const ComputerLogicElement*> Elements;

  void AnnounceTransfer(const string &text, const Elements &from, const ComputerLogicElement &to);
  void CopyValue(const string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to);
  void SetNumber(const string &text, const Elements &from, ComputerLogicBuffer &to, int number);

  void SetPC(int val, const Elements &from = {});
  void SetE(int val);
  void SetF(int val);
  void SetS(int val);
  void SetZ(int val);
  void SetO(int val);
  void SetM(int val);
  void SetC(int val);

  static void CheckAddress(int address);   // throws ProgramError if there is no such cell
  void SetMAR();
  void MoveCommandFromMemToIR();
  void SetRWandAddressBus(int value);
  void ExecuteAssemblyLine();
  void PerformInt();
  void Set256ToMAR();
  void MoveDataFromMBRToMem();
  void MoveDataFromMemToMBR();
  void MoveDataFromMBRToAluMBR();
  void MoveDataFromAToAluA();
  void MoveDataFromAluResToA();
  void PerformALUCommand(AssemblerCommand &command, string mes);
  void PerformALUOperation(AssemblerCommand &command);
};
