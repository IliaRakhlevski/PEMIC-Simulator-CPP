#include "RunController.h"

#include "../../Assembler Program/Compiler.h"

#include <algorithm>
#include <chrono>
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
  restart();
  return {};
}


void RunController::restart()
{
  if (program)
    send<LoadCommand>(*program);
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
