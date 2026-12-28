#pragma once

class AssemblerCommand;
class ControlUnit;


// What a command does. The objects have no state of their own, so one object
// serves all commands of a kind, on any computer.
class PerformAssemblerCommand
{
public:
  virtual void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) = 0;
  virtual ~PerformAssemblerCommand() = default;
};


class PerformAssemblerCommandHLT : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};


class PerformAssemblerCommandIRET : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};


class PerformAssemblerCommandSHL : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandADD : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};


class PerformAssemblerCommandAND : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};


class PerformAssemblerCommandCMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};


class PerformAssemblerCommandIN : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandJE : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandJG : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandJL : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandJMP : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandLDA : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandLDX : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandLDSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandOR : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandOUT : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandSTA : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandSTSW : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandSTX : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};

class PerformAssemblerCommandSUB : public PerformAssemblerCommand
{
public:
  void PerformCommand(ControlUnit &cpu, AssemblerCommand &command) override;
};
