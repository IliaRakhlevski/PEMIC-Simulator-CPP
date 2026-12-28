#pragma once
#include "../Computer Logic Elements/Word.h"
#include <memory>
#include <string>


class AssemblerCommand;
class ControlUnit;
class PerformAssemblerCommand;


enum class Addressing
{
  DIRECT,     // AD is the address
  INDIRECT    // AD + X is the address
};


// The content of a memory cell, a bus or a register: a number or a command
class Assembler
{
public:

  virtual ~Assembler() = default;

  virtual std::unique_ptr<Assembler> copyValue() const = 0;
  virtual std::string toString() const = 0;                          // "-5", "LDA 0 99"
  virtual int getNumber() const = 0;                                 // a command has none: std::logic_error
  virtual const AssemblerCommand* asCommand() const { return nullptr; }   // nullptr for a number
};


class AssemblerCommand : public Assembler
{
  Opcode opcode;
  Addressing addressing;
  int address;
  std::shared_ptr<const PerformAssemblerCommand> performer;   // common to all LDA, all ADD...
  std::string text;

public:

  AssemblerCommand(Opcode opcode, Addressing addressing, int address,
                   std::shared_ptr<const PerformAssemblerCommand> performer, std::string text);

  Opcode getOpcode() const { return opcode; }
  Addressing getAddressing() const { return addressing; }
  int getAddress() const { return address; }

  std::unique_ptr<Assembler> copyValue() const override;
  std::string toString() const override { return text; }
  int getNumber() const override;
  const AssemblerCommand* asCommand() const override { return this; }

  void performCommand(ControlUnit &cpu) const;
};


class AssemblerData : public Assembler
{
  int number;         // a signed number of 24 bits

public:

  explicit AssemblerData(int value) : number(value) {}

  std::unique_ptr<Assembler> copyValue() const override;
  std::string toString() const override { return std::to_string(number); }
  int getNumber() const override { return number; }
};


// A line of a compiled program: what is written, and in which memory cell
class AssemblerLine
{
  int location;
  std::unique_ptr<Assembler> content;

public:

  AssemblerLine(int lineLocation, std::unique_ptr<Assembler> lineContent);

  int getLocation() const { return location; }
  const Assembler& getContent() const { return *content; }
};
