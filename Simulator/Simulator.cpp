#include "Simulator.h"
#include <cstdint>
#include <exception>
#include <utility>


namespace
{
  ElementValue copyElement(const ComputerLogicElement &element)
  {
    return { element.getElementName(), element.getValueText(), element.getBitsText() };
  }
}


Simulator::Simulator(Computer &usedComputer, Channel &usedChannel, std::size_t historyLimit) :
  computer(usedComputer), channel(usedChannel), history(historyLimit), thread([this] { work(); })
{
}


Simulator::~Simulator()
{
  channel.commands.close();   // wakes the thread, wherever it waits
  thread.join();
}


void Simulator::work()
{
  while (!isClosing)
  {
    try
    {
      if (newProgram)
        loadNewProgram();
      else if (target)
        goBack();
      else if (goal == Goal::NONE)
        executeCommand(channel.commands.waitPop().value_or(nullptr));
      else
        performTick();
    }
    catch (const std::exception &error)   // a mistake in the simulator itself
    {
      sendWaitingEvents();
      channel.events.push(TextEvent{ std::string("ERROR: ") + error.what() });
      isSilent = false;
      newProgram.reset();
      target.reset();
      history.clear();
      program.reset();
      stopAt(RunStatus::EMPTY);
    }
  }
}


// No command after a wait means that the channel may be closed
bool Simulator::executeCommand(std::unique_ptr<Command> command)
{
  if (command)
  {
    command->execute(*this);
    return true;
  }

  isClosing = channel.commands.isClosed();
  return false;
}


// Commands are executed as soon as they come, also during a delay. So they
// never gather in the queue, and a pause does not wait for its turn.
void Simulator::waitForTurn()
{
  while (!isInterrupted() && goal != Goal::REPLAY)
  {
    if (goal == Goal::NONE)
      executeCommand(channel.commands.waitPop().value_or(nullptr));
    else if (!executeCommand(channel.commands.waitPopFor(clock.getTimeLeft()).value_or(nullptr)) &&
             clock.getTimeLeft().count() == 0)
      return;
  }
}


void Simulator::performTick()
{
  if (program->isStopped())
  {
    prepare();
    if (isInterrupted() || goal == Goal::NONE)
      return;
  }

  const ControlUnit &cpu = program->getControlUnit();
  const std::uint64_t ticksBefore = cpu.getTickCount();
  remember(false);
  waitingEvents.push_back(TickStarted{ cpu.getCycle(), cpu.getCounter(), ticksBefore + 1 });

  program->tick();

  if (isInterrupted())
    return;

  history.getLast().isOver = true;
  if (cpu.getTickCount() != ticksBefore)
    waitingEvents.push_back(TickEnded{ history.getLast().movements });

  if (program->isStopped())
    stopAt(RunStatus::FINISHED);
  else if (goal == Goal::TICK || goal == Goal::REPLAY || (goal == Goal::COMMAND && isCommandOver()))
    stopAt(RunStatus::PAUSED);
  else
    sendWaitingEvents();
}


// Sets PC and the flags. These are movements too, but not a part of a tick.
void Simulator::prepare()
{
  remember(true);
  program->start();
  if (!isInterrupted())
    history.getLast().isOver = true;
}


// Before every step: how to come back to this moment
void Simulator::remember(bool isPreparation)
{
  int commandAddress = -1;
  if (!history.isEmpty())
  {
    program->completeMemento(history.getLast().before);
    commandAddress = history.getLast().commandAddress;
  }

  const ControlUnit &cpu = program->getControlUnit();
  if (!isPreparation && cpu.getCounter() == 0 && cpu.getCycle() == Cycle::FETCH)
    commandAddress = computer.m_RegPC.getNumber();

  history.add({ program->createMemento(), isPreparation, isPreparation || isCommandOver(), commandAddress });
}


// Restores the computer as it was before the step, and lets work() repeat
// the step. So the other side sees the same as when it was there.
void Simulator::goBack()
{
  const History::Moment moment = *std::exchange(target, std::nullopt);

  waitingEvents.clear();
  isSilent = true;
  program->completeMemento(history.getLast().before);
  while (history.getSize() > moment.step)
  {
    program->restore(history.getLast().before);
    history.removeLast();
  }
  isSilent = false;

  if (moment.movements == 0 && program->isStopped())   // the beginning, there is nothing to repeat
  {
    setStatus(RunStatus::READY);
    sendState();
    return;
  }

  channel.events.push(TicksCancelled{ program->isStopped() ? 0 : program->getControlUnit().getTickCount() + 1 });
  setStatus(RunStatus::PAUSED);
  sendState();
  movementsToReplay = moment.movements;
  goal = Goal::REPLAY;
}


bool Simulator::isCommandOver() const
{
  const ControlUnit &cpu = program->getControlUnit();
  return cpu.getCounter() == 0 && cpu.getCycle() != Cycle::EXECUTE;
}


void Simulator::loadNewProgram()
{
  waitingEvents.clear();
  target.reset();
  history.clear();
  isSilent = true;
  program.reset();   // before the new one: it removes its observers from the computer
  program = std::make_unique<ProgramRunning>(computer, std::move(*newProgram));
  newProgram.reset();
  program->addObserver(*this);
  program->loadProgToMemory();
  isSilent = false;

  setStatus(RunStatus::READY);
  sendState();
}


// --- the commands ---

void Simulator::load(CompiledProgram compiledProgram)
{
  // The current tick must end first. Until then nothing waits and nothing is reported.
  newProgram = std::move(compiledProgram);
  goal = Goal::NONE;
}


void Simulator::run()
{
  if (status != RunStatus::EMPTY && status != RunStatus::FINISHED)
    setGoal(Goal::PROGRAM);
}


void Simulator::pause()
{
  if (goal != Goal::NONE)
  {
    goal = Goal::NONE;
    setStatus(RunStatus::PAUSED);
  }
}


void Simulator::forward(StepSize size)
{
  if (status != RunStatus::READY && status != RunStatus::PAUSED)
    return;

  switch (size)
  {
    case StepSize::MOVEMENT: setGoal(Goal::MOVEMENT); break;
    case StepSize::TICK:     setGoal(Goal::TICK);     break;
    case StepSize::COMMAND:  setGoal(Goal::COMMAND);  break;
  }
}


void Simulator::back(StepSize size)
{
  if (status != RunStatus::PAUSED && status != RunStatus::FINISHED)
    return;

  // The current tick must end first, as when a program is loaded
  target = history.findPrevious(size);
  if (!target)
    channel.events.push(HistoryEnded{ history.getSize() });
}


void Simulator::setDelay(std::chrono::milliseconds delay)
{
  clock.setDelay(delay);
}


void Simulator::sendState()
{
  StateEvent state;
  state.status = status;
  if (program)
  {
    const ControlUnit &cpu = program->getControlUnit();
    state.cycle = cpu.getCycle();
    state.time = cpu.getCounter();
    state.tickCount = cpu.getTickCount();
  }

  if (!history.isEmpty())
    state.commandAddress = history.getLast().commandAddress;

  for (const ComputerLogicElement *element : computer.getElements())
    state.values.push_back(copyElement(*element));

  for (const ComputerLogicBuffer &cell : computer.m_Memory.getCells())
    if (!cell.getValue().isEmpty())
      state.values.push_back(copyElement(cell));

  channel.events.push(std::move(state));
}


// --- the reports of the computer ---

void Simulator::onStep(const std::string &text)
{
  if (!isSilent && !isInterrupted())
    waitingEvents.push_back(TextEvent{ text });
}


void Simulator::onTransfer(const std::vector<const ComputerLogicElement*> &from, const ComputerLogicElement&)
{
  if (isSilent)
    return;

  waitForTurn();

  sources.clear();
  for (const ComputerLogicElement *element : from)
    sources.push_back(element->getElementName());
}


void Simulator::onElementChanged(const ComputerLogicElement &element)
{
  if (isSilent || isInterrupted())
    return;

  sendWaitingEvents();
  channel.events.push(MovementEvent{ std::exchange(sources, {}), copyElement(element) });
  history.getLast().movements++;
  clock.movementDone();

  if (goal == Goal::MOVEMENT || (goal == Goal::REPLAY && history.getLast().movements == movementsToReplay))
    stopAt(RunStatus::PAUSED);
}


// --- the state of the run ---

void Simulator::setGoal(Goal newGoal)
{
  if (goal == Goal::NONE)
    clock.reset();   // after a pause the first movement comes at once
  goal = newGoal;
  setStatus(RunStatus::RUNNING);
}


void Simulator::stopAt(RunStatus newStatus)
{
  sendWaitingEvents();
  goal = Goal::NONE;
  setStatus(newStatus);
}


void Simulator::setStatus(RunStatus newStatus)
{
  if (status == newStatus)
    return;
  status = newStatus;
  channel.events.push(StatusEvent{ status });
}


void Simulator::sendWaitingEvents()
{
  for (Event &event : waitingEvents)
    channel.events.push(std::move(event));
  waitingEvents.clear();
}
