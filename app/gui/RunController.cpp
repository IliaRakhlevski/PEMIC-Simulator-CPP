#include "RunController.h"
#include "../../Computer Logic Elements/Computer.h"

#include "../../Assembler Program/Compiler.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <variant>


namespace
{
  const int FRAME = 16;   // milliseconds
  const std::size_t MOST_SHOWN = 200;   // events in one frame, if the run is too fast to show them all
}


RunController::RunController(Channel &usedChannel, QObject *parent) : QObject(parent), channel(usedChannel)
{
  connect(&timer, &QTimer::timeout, this, &RunController::takeEvents);
  timer.start(FRAME);
}


std::vector<CompileError> RunController::compile(const QString &text)
{
  CompiledProgram compiled = Compiler::getCompiledProgram(text.toStdString());

  if (!compiled.errors.empty())
    return compiled.errors;

  program = std::move(compiled);
  changesAfterEnd.clear();
  ports.clear();
  interrupts.clear();
  restart();
  return {};
}


void RunController::restart()
{
  if (!program)
    return;

  for (const HandInput &input : std::exchange(changesAfterEnd, {}))
    std::visit([this](const auto &concrete) { remember(concrete); }, input);

  send<LoadCommand>(*program);
  for (const auto &[port, value] : ports)
    changePort(port, value);
  for (const auto &[number, isWaiting] : interrupts)
    changeInterrupt(number, isWaiting);
}


void RunController::run()
{
  if (status == RunStatus::FINISHED)
    restart();
  send<RunCommand>();
}


void RunController::pause()
{
  send<PauseCommand>();
}


void RunController::forward(StepSize size)
{
  send<ForwardCommand>(size);
}


void RunController::back(StepSize size)
{
  send<BackCommand>(size);
}


void RunController::setDelay(int milliseconds)
{
  send<SetDelayCommand>(std::chrono::milliseconds(milliseconds));
}


void RunController::changeCell(int address, const QString &text)
{
  const CompiledCell cell = Compiler::getCompiledCell(text.toStdString());
  if (cell.error.empty())
    send<ChangeByHandCommand>(std::vector<AssemblerLine>{ { address, cell.content } });
  else
    emit operationChanged(QString("Cell %1 is not changed. '%2': %3").arg(address)
      .arg(text.trimmed(), QString::fromStdString(cell.error)));
}


void RunController::clearMemory(int from, int to)
{
  std::vector<AssemblerLine> cells;
  for (int address = std::min(from, to); address <= std::max(from, to); ++address)
    cells.push_back({ address, Word() });
  send<ChangeByHandCommand>(std::move(cells));
}


void RunController::changePort(int port, int value)
{
  const int largest = (1 << PORT_VALUE_SIZE) - 1;
  if (value >= 0 && value <= largest)
    send<ChangeByHandCommand>(PortInput{ port, value });
  else
    emit operationChanged(QString("Port %1 is not changed. %2: a port holds a number from 0 to %3")
      .arg(port).arg(value).arg(largest));
}


void RunController::changeInterrupt(int number, bool isWaiting)
{
  send<ChangeByHandCommand>(InterruptInput{ number, isWaiting });
}


void RunController::askOrigin(const QString &element)
{
  send<SendOriginCommand>(element.toStdString());
}


void RunController::remember(const std::vector<AssemblerLine> &cells)
{
  std::map<int, Word> memory;
  for (const AssemblerLine &line : program->lines)
    memory[line.location] = line.content;
  for (const AssemblerLine &cell : cells)
    memory[cell.location] = cell.content;

  program->lines.clear();
  for (const auto &[address, content] : memory)
    if (!content.isEmpty())
      program->lines.push_back({ address, content });
}


void RunController::takeEvents()
{
  const auto batch = channel.events.takeAll();

  // Too fast for the eye: only the last events are shown, but the window stays quick
  std::size_t skipped = 0;
  if (batch.lostCount > 0)
  {
    skipped = batch.values.size() - std::min(batch.values.size(), MOST_SHOWN);
    const QString text = QString("... %1 events were too fast to be shown ...").arg(batch.lostCount + skipped);
    newLines.push_back({ text, tickNumber });
    send<SendStateCommand>();   // some values on the screen may be old
  }

  std::size_t index = 0;
  for (const Event &event : batch.values)
    if (index++ >= skipped || !canBeLost(event))
      std::visit([this](const auto &concrete) { show(concrete); }, event);

  sendLog();
}


void RunController::sendLog()
{
  if (!newLines.isEmpty())
    emit logged(std::exchange(newLines, {}));
}


void RunController::setStatus(RunStatus newStatus)
{
  status = newStatus;
  if (status != RunStatus::FINISHED)
    changesAfterEnd.clear();
  emit statusChanged(status);
}


void RunController::addToLog(const QString &text)
{
  newLines.push_back({ tickName.leftJustified(4) + text, tickNumber });
}


void RunController::show(const TextEvent &event)
{
  const QString text = QString::fromStdString(event.text);
  addToLog(text);

  lastText = text.trimmed();
  if (lastText.startsWith("ERROR"))
    errorText = lastText;
}


void RunController::show(const TickStarted &event)
{
  tickName = QString("t%1").arg(event.time);
  tickNumber = event.number;
  emit tickStarted(event);
}


void RunController::show(const TickEnded &event)
{
  if (event.movements > 0)
    return;

  addToLog("        Nothing to do in this tick");
  emit operationChanged("Nothing to do in this tick");
}


void RunController::show(const MovementEvent &event)
{
  emit moved(event);
  emit operationChanged(lastText);
}


void RunController::show(const StatusEvent &event)
{
  setStatus(event.status);
  if (event.status == RunStatus::FINISHED || event.status == RunStatus::EMPTY)
    emit operationChanged(errorText.isEmpty() ? lastText : errorText);
}


void RunController::show(const StateEvent &event)
{
  if (event.status == RunStatus::READY)   // a program has just been loaded
  {
    newLines.clear();
    lastText.clear();
    errorText.clear();
    tickName.clear();
    tickNumber = 0;
    emit programLoaded();
    emit operationChanged("The program is loaded");
  }
  setStatus(event.status);
  emit stateReceived(event);
}


void RunController::show(const ChangedByHand &event)
{
  // Before the start and after the end the next run has the change too. During a run it is
  // only an experiment with this run. After the end a step back can still cancel it.
  if (status == RunStatus::READY)
    std::visit([this](const auto &concrete) { remember(concrete); }, event.input);
  else if (status == RunStatus::FINISHED)
    changesAfterEnd.push_back(event.input);

  const QString text = QString::fromStdString(event.text);
  addToLog(text);
  emit changedByHand(event);
  emit operationChanged(text);
}


void RunController::show(const TicksCancelled &event)
{
  sendLog();
  tickName.clear();
  tickNumber = 0;
  lastText.clear();
  errorText.clear();
  emit ticksCancelled(event.firstTick);
}


void RunController::show(const HistoryEnded &event)
{
  emit operationChanged(QString("Cannot go back further: only the last %1 ticks are remembered").arg(event.limit));
}
