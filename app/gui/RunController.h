#pragma once
#include "../../Simulator/Channel.h"
#include "LogView.h"

#include <QList>
#include <QObject>
#include <QTimer>

#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>


// The window's end of the channel. It turns clicks into commands, and about 60
// times a second takes the events and gives each of them to the part of the
// window that shows it. The window never sees the computer itself.
class RunController : public QObject
{
  Q_OBJECT

public:
  explicit RunController(Channel &usedChannel, QObject *parent = nullptr);

  // Compiles the text and, if it has no errors, loads it. Returns the errors.
  std::vector<CompileError> compile(const QString &text);

  void restart();   // loads the same program again

  RunStatus getStatus() const { return status; }
  void run();       // a finished program starts from the beginning
  void pause();
  void forward(StepSize size);
  void back(StepSize size);
  void setDelay(int milliseconds);
  void changeCell(int address, const QString &text);
  void clearMemory(int from, int to);
  void changePort(int port, int value);
  void changeInterrupt(int number, bool isWaiting);
  void askOrigin(const QString &element);   // originReceived is the answer

signals:
  void statusChanged(RunStatus status);
  void stateReceived(const StateEvent &state);
  void programLoaded();
  void tickStarted(const TickStarted &tick);
  void moved(const MovementEvent &movement);
  void operationChanged(const QString &text);
  void logged(const QList<LogLine> &lines);
  void ticksCancelled(std::uint64_t firstTick);
  void changedByHand(const ChangedByHand &change);
  void originReceived(const OriginEvent &origin);

private:
  template <typename T, typename... Arguments>
  void send(Arguments&&... arguments)
  {
    channel.commands.push(std::make_unique<T>(std::forward<Arguments>(arguments)...));
  }


  // What the next runs begin with. One for every kind of input.
  void remember(const std::vector<AssemblerLine> &cells);
  void remember(const PortInput &input) { ports[input.port] = input.value; }
  void remember(const InterruptInput &input) { interrupts[input.number] = input.isWaiting; }

  void takeEvents();
  void setStatus(RunStatus newStatus);
  void addToLog(const QString &text);
  void sendLog();

  // One for every kind of event
  void show(const TextEvent &event);
  void show(const TickStarted &event);
  void show(const TickEnded &event);
  void show(const MovementEvent &event);
  void show(const StatusEvent &event);
  void show(const StateEvent &event);
  void show(const ChangedByHand &event);
  void show(const TicksCancelled &event);
  void show(const HistoryEnded &event);
  void show(const OriginEvent &event) { emit originReceived(event); }

  Channel &channel;
  QTimer timer;
  std::optional<CompiledProgram> program;   // the last one that was loaded
  std::map<int, int> ports;                 // set by hand before the start
  std::map<int, bool> interrupts;
  std::vector<HandInput> changesAfterEnd;   // by hand, for the next run
  RunStatus status = RunStatus::EMPTY;

  QString lastText;
  QString errorText;
  QString tickName;        // "t0" - "t3", empty before the first tick
  std::uint64_t tickNumber = 0;
  QList<LogLine> newLines;    // go to the log all together
};
