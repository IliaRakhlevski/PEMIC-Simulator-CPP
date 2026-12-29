#pragma once
#include "../Assembler Program/CompiledProgram.h"
#include <variant>
#include <vector>


struct PortInput
{
  int port;    // 0 - 3
  int value;   // 0 - 255
};


struct InterruptInput
{
  int number;       // 0 - 255
  bool isWaiting;   // false cancels an interrupt that was not performed yet
};


// What the user changes in the computer by hand: memory cells (an empty word clears a cell),
// or a signal from the outside. The registers are changed only by the computer itself.
using HandInput = std::variant<std::vector<AssemblerLine>, PortInput, InterruptInput>;
