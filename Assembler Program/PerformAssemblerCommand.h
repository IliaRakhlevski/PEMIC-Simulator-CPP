#pragma once
#include "../Computer Logic Elements/Word.h"


class ControlUnit;


// What a command does. The objects have no state of their own, so one object
// serves all commands of a kind, on any computer.
class PerformAssemblerCommand
{
public:
  virtual void performCommand(ControlUnit &cpu, const Word &command) const = 0;
  virtual ~PerformAssemblerCommand() = default;

  static const PerformAssemblerCommand& get(Opcode opcode);   // the object for a command
};


class PerformAssemblerCommandHLT : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandIRET : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSHL : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandADD : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandAND : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandCMP : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandIN : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJE : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJG : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJL : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandJMP : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandLDA : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandLDX : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandLDSW : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandOR : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandOUT : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTA : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTSW : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSTX : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};


class PerformAssemblerCommandSUB : public PerformAssemblerCommand
{
public:
  void performCommand(ControlUnit &cpu, const Word &command) const override;
};
