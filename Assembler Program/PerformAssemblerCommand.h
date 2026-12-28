#pragma once
#include "../Computer Logic Elements/Word.h"


class ControlUnit;


// What a command does on the ticks t0, t1 and t2 of the execute cycle, as in
// the tables of the book. A tick on which nothing happens is not overridden.
// t3 is the same for all commands and belongs to ControlUnit.
// The objects have no state of their own, so one object serves all commands
// of a kind, on any computer.
class PerformAssemblerCommand
{
public:
  virtual ~PerformAssemblerCommand() = default;

  virtual void t0(ControlUnit &cpu, const Word &command) const = 0;
  virtual void t1(ControlUnit &cpu, const Word &command) const { (void)cpu; (void)command; }
  virtual void t2(ControlUnit &cpu, const Word &command) const { (void)cpu; (void)command; }

  static const PerformAssemblerCommand& get(Opcode opcode);   // the object for a command
};


// The commands that read a memory cell: t0 gives its address, t1 reads it to MBR
class PerformAssemblerCommandRead : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
  void t1(ControlUnit &cpu, const Word &command) const override;
};


// The commands that write a memory cell: t0 gives its address, t2 writes MBR to it
class PerformAssemblerCommandWrite : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
  void t2(ControlUnit &cpu, const Word &command) const override;
};


// The ALU commands with an operand in memory: t2 calculates
class PerformAssemblerCommandALU : public PerformAssemblerCommandRead
{
public:
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandADD : public PerformAssemblerCommandALU
{
};


class PerformAssemblerCommandAND : public PerformAssemblerCommandALU
{
};


class PerformAssemblerCommandCMP : public PerformAssemblerCommandALU
{
};


class PerformAssemblerCommandOR : public PerformAssemblerCommandALU
{
};


class PerformAssemblerCommandSUB : public PerformAssemblerCommandALU
{
};


class PerformAssemblerCommandLDA : public PerformAssemblerCommandRead
{
public:
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandLDX : public PerformAssemblerCommandRead
{
public:
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandLDSW : public PerformAssemblerCommandRead
{
public:
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTA : public PerformAssemblerCommandWrite
{
public:
  void t1(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTX : public PerformAssemblerCommandWrite
{
public:
  void t1(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTSW : public PerformAssemblerCommandWrite
{
public:
  void t1(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJMP : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJE : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJG : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJL : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSHL : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandHLT : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandIRET : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
  void t1(ControlUnit &cpu, const Word &command) const override;
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandIN : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
  void t1(ControlUnit &cpu, const Word &command) const override;
  void t2(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandOUT : public PerformAssemblerCommand
{
public:
  void t0(ControlUnit &cpu, const Word &command) const override;
  void t1(ControlUnit &cpu, const Word &command) const override;
  void t2(ControlUnit &cpu, const Word &command) const override;
};
