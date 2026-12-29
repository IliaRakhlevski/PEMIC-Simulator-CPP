#pragma once
#include "../Assembler Program/ProgramRunning.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Observer/ISimulatorObserver.h"
#include "Channel.h"
#include "Clock.h"
#include "History.h"
#include "Origins.h"
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>


// Runs programs on one computer in a thread of its own. It takes commands
// from the channel and answers with events.
//
// It stops before a movement, not after it: then the other side always sees
// exactly what the computer holds, also in the middle of a tick.
//
// Nobody else may touch the computer while this object lives.
class Simulator final : private ICommandTarget, private ISimulatorObserver
{
public:

  // Both must live longer than this object. The limit says how many ticks one can go back.
  Simulator(Computer &usedComputer, Channel &usedChannel, std::size_t historyLimit = History::DEFAULT_LIMIT);
  ~Simulator() override;   // ends the thread, also in the middle of a run

  Simulator(const Simulator&) = delete;
  Simulator& operator=(const Simulator&) = delete;

private:

  // How far to go before the next pause. REPLAY repeats a part of a step after going back, without delays.
  enum class Goal { NONE, MOVEMENT, TICK, COMMAND, PROGRAM, REPLAY };

  // the commands
  void load(CompiledProgram compiledProgram) override;
  void run() override;
  void pause() override;
  void forward(StepSize size) override;
  void back(StepSize size) override;
  void changeByHand(HandInput input) override;
  void setDelay(std::chrono::milliseconds delay) override;
  void sendState() override;
  void sendOrigin(const std::string &element) override;

  // what the computer reports
  void onStep(const std::string &text) override;
  void onTransfer(const std::vector<const ComputerLogicElement*> &from, const ComputerLogicElement &to) override;
  void onElementChanged(const ComputerLogicElement &element) override;

  void work();             // the whole life of the thread
  bool executeCommand(std::unique_ptr<Command> command);
  void waitForTurn();      // until the next movement is allowed
  void performTick();
  void prepare();
  void loadNewProgram();
  void goBack();
  void remember(bool isPreparation);
  void finishReplay();
  bool leaveOnlyChanges(HandInput &input) const;   // false if nothing would change
  void writeByHand(HandInput input, bool isAfterStep);
  void replayChanges(bool isAfterStep);
  void rememberOrigin(const ComputerLogicElement &element);

  bool isInterrupted() const { return isClosing || newProgram || target; }
  bool isCommandOver() const;
  void setGoal(Goal newGoal);
  void stopAt(RunStatus newStatus);
  void setStatus(RunStatus newStatus);
  void sendWaitingEvents();

  Computer &computer;
  Channel &channel;
  Clock clock;

  std::unique_ptr<ProgramRunning> program;
  std::optional<CompiledProgram> newProgram;   // waits for the end of the current tick
  std::optional<History::Moment> target;       // where to go back to, waits for the same
  std::optional<HandInput> inputToWrite;       // by hand, when the target is reached
  Goal goalAfterReplay = Goal::NONE;           // to go on with a run that was going on
  History history;
  Origins origins;
  int movementsToReplay = 0;
  bool isWholeStepReplayed = false;
  std::deque<HandChange> changesToReplay;
  Goal goal = Goal::NONE;
  RunStatus status = RunStatus::EMPTY;
  bool isClosing = false;
  bool isSilent = false;                       // the changes of loading are not movements

  std::vector<Event> waitingEvents;            // are sent when the next movement begins
  std::vector<SourceValue> sources;            // of the movement that is going on

  std::thread thread;   // the last one: everything above is ready when it starts
};
