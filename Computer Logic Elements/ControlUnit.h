#pragma once
#include "../Assembler Program/AssemblerLine.h"
#include <stdexcept>
#include <string>
#include <vector>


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

  explicit ControlUnit(Computer &usedComputer);

  Computer& getComputer() { return computer; }

  // the command in IR, which remains the owner
  const AssemblerCommand& getCurrentCommand() const;

  void setCurrentOperString(const std::string &spaces, const std::string &text);

  // elements a value comes from; empty for a constant
  using Elements = std::vector<const ComputerLogicElement*>;

  void announceTransfer(const std::string &text, const Elements &from, const ComputerLogicElement &to);
  void copyValue(const std::string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to);
  void setNumber(const std::string &text, const Elements &from, ComputerLogicBuffer &to, int number);

  void setPC(int value, const Elements &from = {});
  void setE(int value);
  void setF(int value);
  void setS(int value);
  void setZ(int value);
  void setO(int value);
  void setM(int value);
  void setC(int value);

  static void checkAddress(int address);   // throws ProgramError if there is no such cell
  void setMAR();
  void moveCommandFromMemToIR();
  void setRWandAddressBus(int value);
  void executeAssemblyLine();
  void performInt();
  void set256ToMAR();
  void moveDataFromMBRToMem();
  void moveDataFromMemToMBR();
  void moveDataFromMBRToAluMBR();
  void moveDataFromAToAluA();
  void moveDataFromAluResToA();
  void performALUCommand(const AssemblerCommand &command, const std::string &message);
  void performALUOperation(const AssemblerCommand &command);
};
