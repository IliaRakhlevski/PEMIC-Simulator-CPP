#pragma once
#include "../Assembler Program/CompiledProgram.h"
#include "HandInput.h"
#include <chrono>
#include <string>
#include <utility>


enum class StepSize
{
  MOVEMENT,   // one value comes to one element
  TICK,
  COMMAND     // or one interrupt cycle
};


// What the commands can ask for. The simulator implements it privately,
// so nobody can call it directly from another thread.
class ICommandTarget
{
public:
  virtual ~ICommandTarget() = default;

  virtual void load(CompiledProgram program) = 0;   // also stops the run
  virtual void run() = 0;
  virtual void pause() = 0;
  virtual void forward(StepSize size) = 0;          // ignored while the program runs
  virtual void back(StepSize size) = 0;             // the same
  virtual void changeByHand(HandInput input) = 0;   // the memory is not changed while the program runs
  virtual void setDelay(std::chrono::milliseconds delay) = 0;
  virtual void sendState() = 0;
  virtual void sendOrigin(const std::string &element) = 0;
};


// A command from the other side to the simulator. It is created in one
// thread and executed in the thread of the simulator.
class Command
{
public:
  virtual ~Command() = default;
  virtual void execute(ICommandTarget &target) = 0;
};


class LoadCommand : public Command
{
  CompiledProgram program;

public:
  explicit LoadCommand(CompiledProgram compiledProgram) : program(std::move(compiledProgram)) {}
  void execute(ICommandTarget &target) override { target.load(std::move(program)); }
};


class RunCommand : public Command
{
public:
  void execute(ICommandTarget &target) override { target.run(); }
};


class PauseCommand : public Command
{
public:
  void execute(ICommandTarget &target) override { target.pause(); }
};


class ForwardCommand : public Command
{
  StepSize size;

public:
  explicit ForwardCommand(StepSize stepSize) : size(stepSize) {}
  void execute(ICommandTarget &target) override { target.forward(size); }
};


// Cancels the last movement, tick or command. Works in a pause and after the end.
class BackCommand : public Command
{
  StepSize size;

public:
  explicit BackCommand(StepSize stepSize) : size(stepSize) {}
  void execute(ICommandTarget &target) override { target.back(size); }
};


// Memory cells, a port or an interrupt
class ChangeByHandCommand : public Command
{
  HandInput input;

public:
  explicit ChangeByHandCommand(HandInput newInput) : input(std::move(newInput)) {}
  void execute(ICommandTarget &target) override { target.changeByHand(std::move(input)); }
};


// The time between two movements; 0 means full speed
class SetDelayCommand : public Command
{
  std::chrono::milliseconds delay;

public:
  explicit SetDelayCommand(std::chrono::milliseconds newDelay) : delay(newDelay) {}
  void execute(ICommandTarget &target) override { target.setDelay(delay); }
};


class SendStateCommand : public Command
{
public:
  void execute(ICommandTarget &target) override { target.sendState(); }
};


// Asks why an element holds what it holds. Works at any time, also during a run.
class SendOriginCommand : public Command
{
  std::string element;

public:
  explicit SendOriginCommand(std::string elementName) : element(std::move(elementName)) {}
  void execute(ICommandTarget &target) override { target.sendOrigin(element); }
};
