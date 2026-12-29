#include "Simulator.h"
#include "../Assembler Program/InstructionTable.h"
#include <algorithm>
#include <cstdint>
#include <exception>
#include <utility>


namespace
{
  ElementValue copyElement(const ComputerLogicElement &element)
  {
    return { element.getElementName(), element.getValueText(), element.getBitsText() };
  }


  // For the log: "Cell 98 is changed by hand: LDA 0 5"
  std::string describe(const std::vector<AssemblerLine> &cells)
  {
    const bool isCleared = std::all_of(cells.begin(), cells.end(),
      [](const AssemblerLine &cell) { return cell.content.isEmpty(); });
    const std::string change = isCleared ? "cleared by hand" : "changed by hand";

    if (cells.size() > 1)
      return std::to_string(cells.size()) + " cells are " + change;
    return "Cell " + std::to_string(cells[0].location) + " is " + change +
      (isCleared ? "" : ": " + InstructionTable::getText(cells[0].content));
  }


  std::string describe(const PortInput &input)
  {
    return "Port " + std::to_string(input.port) + " is changed by hand: " + std::to_string(input.value);
  }


  std::string describe(const InterruptInput &input)
  {
    return "Interrupt " + std::to_string(input.number) + (input.isWaiting ? " is set by hand" : " is cancelled by hand");
  }


  // These put the input into the computer and return the elements that have changed

  using Elements = std::vector<const ComputerLogicElement*>;


  Elements write(Computer &computer, const std::vector<AssemblerLine> &cells)
  {
    Elements elements;
    for (const AssemblerLine &cell : cells)
    {
      computer.m_Memory.setCellValue(cell.location, cell.content);
      elements.push_back(&computer.m_Memory.getCell(cell.location));
    }
    return elements;
  }


  Elements write(Computer &computer, const PortInput &input)
  {
    computer.getPort(input.port).setValue(Word::fromNumber(input.value));
    return { &computer.getPort(input.port) };
  }


  Elements write(Computer &computer, const InterruptInput &input)
  {
    computer.m_RegINT.setValue(input.number, input.isWaiting);
    return { &computer.m_RegINT };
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
      inputToWrite.reset();
      goalAfterReplay = Goal::NONE;
      changesToReplay.clear();
      history.clear();
      origins.clear();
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
// But when the time has come, only those that are already here are executed: the
// other side may send without a break, and that must not stop the computer.
void Simulator::waitForTurn()
{
  std::optional<std::size_t> commandsLeft;   // is counted when the time has come

  while (!isInterrupted() && goal != Goal::REPLAY)
  {
    const std::chrono::milliseconds timeLeft = clock.getTimeLeft();
    if (goal == Goal::NONE || timeLeft.count() > 0)
    {
      commandsLeft.reset();
      executeCommand((goal == Goal::NONE ? channel.commands.waitPop() : channel.commands.waitPopFor(timeLeft)).value_or(nullptr));
      continue;
    }

    if (!commandsLeft)
      commandsLeft = channel.commands.getSize();
    if (*commandsLeft == 0)
    {
      isClosing = channel.commands.isClosed();
      return;
    }
    --*commandsLeft;
    executeCommand(channel.commands.tryPop().value_or(nullptr));
  }
}


void Simulator::performTick()
{
  if (program->isStopped())
  {
    prepare();
    if (goal == Goal::REPLAY && !isInterrupted())
      finishReplay();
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
  else if (goal == Goal::REPLAY)
    finishReplay();
  else if (goal == Goal::TICK || (goal == Goal::COMMAND && isCommandOver()))
    stopAt(RunStatus::PAUSED);
  else
    sendWaitingEvents();

  replayChanges(true);
}


// Sets PC and the flags. These are movements too, but not a part of a tick.
void Simulator::prepare()
{
  remember(true);
  program->start();
  if (isInterrupted())
    return;

  history.getLast().isOver = true;
  replayChanges(true);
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

  history.add({ program->createMemento(), isPreparation, isPreparation || isCommandOver(), commandAddress, cpu.getCycle() });
}


// Restores the computer as it was before the step, and lets work() repeat
// the step. So the other side sees the same as when it was there.
void Simulator::goBack()
{
  const History::Moment moment = *std::exchange(target, std::nullopt);
  const HistoryStep &step = history.getStep(moment.step);
  const bool isBeginning = step.isPreparation && moment.movements == 0;
  changesToReplay.assign(step.changes.begin(), step.changes.begin() + moment.changes);
  isWholeStepReplayed = step.isOver && moment.movements == step.movements;
  if (inputToWrite && !isBeginning)
  {
    changesToReplay.push_back({ std::move(*inputToWrite), moment.movements, step.isOver });
    inputToWrite.reset();
  }

  waitingEvents.clear();
  isSilent = true;
  program->completeMemento(history.getLast().before);
  while (history.getSize() > moment.step)
  {
    program->restore(history.getLast().before);
    origins.undo(history.getLast().originChanges);
    history.removeLast();
  }
  isSilent = false;

  if (isBeginning)   // there is nothing to repeat
  {
    setStatus(RunStatus::READY);
    sendState();
    if (inputToWrite)
      writeByHand(*std::exchange(inputToWrite, std::nullopt), true);
    if (goalAfterReplay != Goal::NONE)
      setGoal(std::exchange(goalAfterReplay, Goal::NONE));
    return;
  }

  channel.events.push(TicksCancelled{ program->isStopped() ? 0 : program->getControlUnit().getTickCount() + 1 });
  if (goalAfterReplay == Goal::NONE)
    setStatus(RunStatus::PAUSED);
  sendState();
  movementsToReplay = moment.movements;
  goal = Goal::REPLAY;
}


// A run that was going on goes on
void Simulator::finishReplay()
{
  if (goalAfterReplay == Goal::NONE)
    stopAt(RunStatus::PAUSED);
  else
  {
    sendWaitingEvents();
    goal = std::exchange(goalAfterReplay, Goal::NONE);
  }
}


void Simulator::writeByHand(HandInput input, bool isAfterStep)
{
  isSilent = true;
  const Elements elements = std::visit([this](const auto &concrete) { return write(computer, concrete); }, input);
  isSilent = false;

  std::vector<ElementValue> values;
  for (const ComputerLogicElement *element : elements)
  {
    values.push_back(copyElement(*element));
    Origins::Change change = origins.set(*element, { OriginKind::HAND });
    if (!history.isEmpty())
      history.getLast().originChanges.push_back(std::move(change));
  }

  std::string text = std::visit([](const auto &concrete) { return describe(concrete); }, input);
  channel.events.push(ChangedByHand{ std::move(text), std::move(values), input });
  if (!history.isEmpty())
    history.getLast().changes.push_back({ std::move(input), history.getLast().movements, isAfterStep });
}


bool Simulator::leaveOnlyChanges(HandInput &input) const
{
  if (const auto *port = std::get_if<PortInput>(&input))
    return port->port >= 0 && port->port < PORT_COUNT && port->value >= 0 && port->value < (1 << PORT_VALUE_SIZE) &&
           computer.getPort(port->port).getNumber() != port->value;

  if (const auto *interrupt = std::get_if<InterruptInput>(&input))
    return interrupt->number >= 0 && interrupt->number < INT_REG_SIZE &&
           computer.m_RegINT.getValue(interrupt->number) != interrupt->isWaiting;

  auto &cells = std::get<std::vector<AssemblerLine>>(input);
  const auto isSame = [this](const AssemblerLine &cell)
  {
    return computer.m_Memory.getCell(cell.location).getValue() == cell.content;
  };
  cells.erase(std::remove_if(cells.begin(), cells.end(), isSame), cells.end());
  return !cells.empty();
}


// The changes that were made at this place when the step was done for the first time
void Simulator::replayChanges(bool isAfterStep)
{
  while (!changesToReplay.empty() && changesToReplay.front().isAfterStep == isAfterStep &&
         changesToReplay.front().movementsBefore == history.getLast().movements)
  {
    HandChange change = std::move(changesToReplay.front());
    changesToReplay.pop_front();
    writeByHand(std::move(change.input), isAfterStep);
  }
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
  inputToWrite.reset();
  goalAfterReplay = Goal::NONE;
  changesToReplay.clear();
  history.clear();
  origins.clear();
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


void Simulator::changeByHand(HandInput input)
{
  // Ports and interrupts come from the outside, so they may come at any time
  const bool isMemory = std::holds_alternative<std::vector<AssemblerLine>>(input);
  if (status == RunStatus::EMPTY || (status == RunStatus::RUNNING && isMemory) || !leaveOnlyChanges(input))
    return;

  if (history.isEmpty() || history.getLast().isOver)
  {
    writeByHand(std::move(input), true);
    return;
  }

  // In the middle of a tick the next movement is already prepared with the old values.
  // So the tick begins again, and the change is made at the same place of it.
  target = history.findCurrent();
  if (target)
  {
    inputToWrite = std::move(input);
    goalAfterReplay = goal;
  }
  else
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


void Simulator::sendOrigin(const std::string &name)
{
  const ComputerLogicElement *element = computer.findElement(name);
  if (element == nullptr)
    return;

  OriginEvent answer{ copyElement(*element), {} };
  if (const Origin *origin = origins.find(*element))
    answer.origin = *origin;
  else if (element->getElementType() == ElementType::MEM_CELL && !answer.element.value.empty())
    answer.origin.kind = OriginKind::PROGRAM;   // only a program could fill it before the run
  channel.events.push(std::move(answer));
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
    sources.push_back({ element->getElementName(), element->getValueText() });
}


void Simulator::rememberOrigin(const ComputerLogicElement &element)
{
  HistoryStep &step = history.getLast();
  Origin origin;
  origin.kind = step.isPreparation ? OriginKind::START : OriginKind::COMPUTER;
  origin.from = std::exchange(sources, {});
  origin.cycle = step.cycle;
  if (!step.isPreparation && step.cycle == Cycle::EXECUTE)
    origin.command = computer.m_RegIR.getValue();
  origin.commandAddress = step.commandAddress;
  origin.tick = program->getControlUnit().getTickCount() + 1;
  step.originChanges.push_back(origins.set(element, std::move(origin)));
}


void Simulator::onElementChanged(const ComputerLogicElement &element)
{
  if (isSilent || isInterrupted())
    return;

  sendWaitingEvents();
  MovementEvent movement{ {}, copyElement(element) };
  for (const SourceValue &source : sources)
    movement.from.push_back(source.name);
  channel.events.push(std::move(movement));
  rememberOrigin(element);
  history.getLast().movements++;
  clock.movementDone();
  replayChanges(false);

  if (goal == Goal::MOVEMENT)
    stopAt(RunStatus::PAUSED);
  else if (goal == Goal::REPLAY && !isWholeStepReplayed && history.getLast().movements == movementsToReplay)
    finishReplay();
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
