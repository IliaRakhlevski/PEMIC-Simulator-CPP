#pragma once
#include "Word.h"
#include <cstdint>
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


// What the control unit is doing; the flags F and E tell it.
enum class Cycle
{
  FETCH,      // F = 1, E = 0: the command at PC goes to IR
  EXECUTE,    // F = 0, E = 1: the command in IR is performed
  INTERRUPT   // F = 0, E = 0: PC is saved and receives the address of the handler
};


// The control unit of one computer. Every cycle takes four ticks, t0 - t3, and
// tick() performs one of them. When the ticks come is decided outside.
// The other functions are the micro-operations the ticks are made of.
class ControlUnit
{
public:

  struct State
  {
    int counter = 0;               // CTR, two bits: the number of the next tick, 0 - 3
    std::uint64_t tickCount = 0;   // all ticks since the start, only to be shown
    bool halted = false;           // HLT has stopped CTR
  };

private:

  Computer &computer;
  State state;

  void fetch(int time);
  void execute(int time);
  void interrupt(int time);

  void setBuses(const std::string &name, ComputerLogicBuffer &addressBus, ComputerLogicBuffer &rwBus, int value);

public:

  explicit ControlUnit(Computer &usedComputer);

  Computer& getComputer() { return computer; }

  void reset();   // before a program starts: t0 of the fetch cycle
  void tick();    // does nothing after HLT

  Cycle getCycle() const;
  int getCounter() const { return state.counter; }
  std::uint64_t getTickCount() const { return state.tickCount; }

  void halt() { state.halted = true; }
  bool isHalted() const { return state.halted; }

  const State& getState() const { return state; }
  void setState(const State &newState) { state = newState; }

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
  void setRWandAddressBus(int value);
  void setRWandAddressBusIO(int value);
  void set256ToMAR();
  void moveDataFromMBRToMem();
  void moveCommandFromMemToMBR();
  void moveDataFromMemToMBR();
  void moveDataFromIOToMBR();
  void moveDataFromMBRToIO();
  void moveDataFromMBRToAluMBR();
  void moveDataFromAToAluA();
  void moveDataFromAluResToA();
  void performALUCommand(const Word &command);
  void performALUOperation(const Word &command);
};
