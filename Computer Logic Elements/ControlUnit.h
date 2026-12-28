#pragma once
#include "Word.h"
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
  bool halted = false;    // HLT has stopped the counter of the control unit

  void setBuses(const std::string &name, ComputerLogicBuffer &addressBus, ComputerLogicBuffer &rwBus, int value);

public:

  explicit ControlUnit(Computer &usedComputer);

  Computer& getComputer() { return computer; }

  void setHalted(bool value) { halted = value; }
  bool isHalted() const { return halted; }

  // the command in IR
  const Word& getCurrentCommand() const;

  void setCurrentOperString(const std::string &spaces, const std::string &text);

  // elements a value comes from; empty for a constant
  using Elements = std::vector<const ComputerLogicElement*>;

  void announceTransfer(const std::string &text, const Elements &from, const ComputerLogicElement &to);
  void copyValue(const std::string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to);
  void setNumber(const std::string &text, const Elements &from, ComputerLogicBuffer &to, int number);
  void setNumber(const Elements &from, ComputerLogicBuffer &to, int number);   // without a text

  void setPC(int value, const Elements &from = {});
  void setE(int value);
  void setF(int value);
  void setS(int value);
  void setZ(int value);
  void setO(int value);
  void setM(int value);
  void setC(int value);

  static void checkAddress(int address);   // throws ProgramError if there is no such cell
  static void checkPort(int number);       // the same for a port
  void setMAR();
  void moveCommandFromMemToIR();
  void setRWandAddressBus(int value);
  void setRWandAddressBusIO(int value);
  void executeAssemblyLine();
  void performInt();
  void set256ToMAR();
  void moveDataFromMBRToMem();
  void moveDataFromMemToMBR();
  void moveDataFromIOToMBR();
  void moveDataFromMBRToIO();
  void moveDataFromMBRToAluMBR();
  void moveDataFromAToAluA();
  void moveDataFromAluResToA();
  void performALUCommand(const Word &command, const std::string &message);
  void performALUOperation(const Word &command);
};
