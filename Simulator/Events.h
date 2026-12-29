#pragma once
#include "../Computer Logic Elements/ControlUnit.h"
#include "HandInput.h"
#include "Origin.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>


// What the simulator tells the other side. The events are copies: they hold
// no pointers to the computer, so another thread can read them at any time.


enum class RunStatus
{
  EMPTY,      // no program
  READY,      // loaded, not started
  RUNNING,
  PAUSED,
  FINISHED
};


struct ElementValue
{
  std::string name;    // "Register PC", "MemoryCell_100"
  std::string value;   // "100", "LDA 0 98"
  std::string bits;
};


// A line for the log
struct TextEvent
{
  std::string text;
};


struct TickStarted
{
  Cycle cycle;
  int time;              // 0 - 3
  std::uint64_t number;  // the first tick of a run is 1
};


struct TickEnded
{
  int movements;   // 0: there was nothing to do in this tick
};


// A value has come to the element 'to'
struct MovementEvent
{
  std::vector<std::string> from;   // names, empty for a constant
  ElementValue to;
};


struct StatusEvent
{
  RunStatus status;
};


// Everything at once: after a program is loaded, or by request
struct StateEvent
{
  RunStatus status = RunStatus::EMPTY;
  Cycle cycle = Cycle::FETCH;
  int time = 0;                      // of the next tick
  std::uint64_t tickCount = 0;
  int commandAddress = -1;           // of the command that is performed, -1 before the first one
  std::vector<ElementValue> values;  // a memory cell that is not here is empty
};


// The user has changed something by hand
struct ChangedByHand
{
  std::string text;                     // for the log
  std::vector<ElementValue> elements;   // the new values
  HandInput input;                      // of the cells, only those that really changed
};


// A step back, or a change in the middle of a tick. All that was told about this tick and the later ones does not count
// any more. A StateEvent follows, and then the tick is told again, up to the new place.
struct TicksCancelled
{
  std::uint64_t firstTick;   // 0: also the preparation before the first tick
};


// The place to go back to is not remembered any more
struct HistoryEnded
{
  std::size_t limit;   // in ticks
};


// The answer to the question why an element holds this value
struct OriginEvent
{
  ElementValue element;
  Origin origin;
};


using Event = std::variant<TextEvent, TickStarted, TickEnded, MovementEvent, StatusEvent, StateEvent,
                           ChangedByHand, TicksCancelled, HistoryEnded, OriginEvent>;


// At full speed there are millions of movements, and some of them may be lost.
// The others must arrive always: the buttons and the log depend on them.
inline bool canBeLost(const Event &event)
{
  return !std::holds_alternative<StatusEvent>(event) && !std::holds_alternative<StateEvent>(event) &&
         !std::holds_alternative<ChangedByHand>(event) && !std::holds_alternative<TicksCancelled>(event) &&
         !std::holds_alternative<OriginEvent>(event);
}
